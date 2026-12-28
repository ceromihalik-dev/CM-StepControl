package main

import (
	"bytes"
	"context"
	"crypto/sha256"
	"crypto/tls"
	"encoding/binary"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net"
	"net/http"
	"os"
	"path/filepath"
	"runtime"
	"strconv"
	"strings"
	"time"
	"unicode"
	"unicode/utf8"
)

const (
	setupVersion = "1.10.3"
	updateBase   = "https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/"
	updateIndex  = "updates/latest.json"
	updateTarget = "CM-StepControl-ESP8266-4M-D7"
	maxIndex     = 16 * 1024
	maxSetup     = 32 * 1024 * 1024
	maxCMU       = 1024*1024 + 48
)

type artifact struct {
	File   string `json:"file"`
	Size   int64  `json:"size"`
	SHA256 string `json:"sha256"`
}

type manifest struct {
	Schema  int      `json:"schema"`
	Version string   `json:"version"`
	Target  string   `json:"target"`
	Notes   string   `json:"notes"`
	Setup   artifact `json:"setup"`
	CMU     artifact `json:"cmu"`
}

type versionNumbers [3]uint32

// Keine Vorabversionen, Präfixe, führenden Nullen oder Versionsbereiche.
func stableVersion(s string) (versionNumbers, bool) {
	var v versionNumbers
	parts := strings.Split(s, ".")
	if len(parts) != 3 {
		return v, false
	}
	for i, part := range parts {
		if len(part) > 8 {
			return v, false
		}
		number, err := strconv.ParseUint(part, 10, 32)
		if err != nil || strconv.FormatUint(number, 10) != part {
			return v, false
		}
		v[i] = uint32(number)
	}
	return v, true
}
func (m manifest) newer() bool {
	next, ok := stableVersion(m.Version)
	current, known := stableVersion(setupVersion)
	if !ok || !known {
		return false
	}
	for i := range next {
		if next[i] != current[i] {
			return next[i] > current[i]
		}
	}
	return false
}

func (a artifact) valid(file string, min, max int64) bool {
	if a.File != file || a.Size < min || a.Size > max || len(a.SHA256) != 64 || strings.ToLower(a.SHA256) != a.SHA256 {
		return false
	}
	_, err := hex.DecodeString(a.SHA256)
	return err == nil
}

var badManifest = errors.New("Die Versionsdatei ist unvollständig oder ungültig. Bitte später nochmals prüfen.")

func (m manifest) validate() error {
	if m.Schema != 1 || m.Target != updateTarget {
		return errors.New("Die Versionsdatei passt nicht zu CM StepControl für den ESP8266 mit 4 MB und D7.")
	}
	if _, ok := stableVersion(m.Version); !ok {
		return errors.New("Die Versionsdatei enthält keine stabile Versionsnummer im Format 1.2.3.")
	}
	if utf8.RuneCountInString(m.Notes) > 500 {
		return badManifest
	}
	for _, c := range m.Notes {
		if c == utf8.RuneError || (!unicode.IsPrint(c) && c != '\n' && c != '\r' && c != '\t') {
			return badManifest
		}
	}
	prefix := "CM-StepControl-" + m.Version
	if !m.Setup.valid(prefix+"-Setup.exe", 1024*1024, maxSetup) || !m.CMU.valid(prefix+".cmu", 8192+48, maxCMU) {
		return errors.New("Dateiname, Dateigröße oder SHA-256-Angabe in der Versionsdatei ist ungültig.")
	}
	return nil
}

// encoding/json würde doppelte oder nur in der Schreibweise abweichende
// Schlüssel zusammenführen. Diese Versionsdatei akzeptiert exakt Schema 1.
func exactKeys(raw []byte, keys ...string) (map[string]json.RawMessage, error) {
	dec := json.NewDecoder(bytes.NewReader(raw))
	first, err := dec.Token()
	if err != nil || first != json.Delim('{') {
		return nil, badManifest
	}
	m := make(map[string]json.RawMessage, len(keys))
	for dec.More() {
		token, err := dec.Token()
		key, ok := token.(string)
		if err != nil || !ok || m[key] != nil || len(m) >= len(keys) {
			return nil, badManifest
		}
		var value json.RawMessage
		if dec.Decode(&value) != nil || bytes.Equal(value, []byte("null")) {
			return nil, badManifest
		}
		m[key] = value
	}
	end, err := dec.Token()
	if err != nil || end != json.Delim('}') {
		return nil, badManifest
	}
	if _, err = dec.Token(); err != io.EOF {
		return nil, badManifest
	}
	for _, key := range keys {
		if m[key] == nil {
			return nil, badManifest
		}
	}
	return m, nil
}

func parseManifest(raw []byte) (manifest, error) {
	var m manifest
	if len(raw) > maxIndex || !utf8.Valid(raw) {
		return m, badManifest
	}
	root, err := exactKeys(raw, "schema", "version", "target", "notes", "cmu", "setup")
	if err != nil {
		return m, err
	}
	for _, name := range []string{"cmu", "setup"} {
		if _, err = exactKeys(root[name], "file", "size", "sha256"); err != nil {
			return m, err
		}
	}
	if err = json.Unmarshal(raw, &m); err != nil {
		return manifest{}, badManifest
	}
	if err = m.validate(); err != nil {
		return manifest{}, err
	}
	return m, nil
}

// Ausschließlich feste Pfade auf raw.githubusercontent.com. Kein Zugriff
// auf USB, Sicherungsdaten oder Zugangsdaten des Controllers.
type updateSource struct{ transport http.RoundTripper }

func githubSource() updateSource {
	return updateSource{transport: &http.Transport{
		Proxy:                  http.ProxyFromEnvironment,
		DialContext:            (&net.Dialer{Timeout: 8 * time.Second}).DialContext,
		TLSClientConfig:        &tls.Config{MinVersion: tls.VersionTLS12},
		TLSHandshakeTimeout:    8 * time.Second,
		ResponseHeaderTimeout:  12 * time.Second,
		MaxResponseHeaderBytes: 32768,
		DisableCompression:     true,
		DisableKeepAlives:      true,
		ForceAttemptHTTP2:      true,
	}}
}

func updateError(ctx context.Context, err error) error {
	if errors.Is(ctx.Err(), context.Canceled) || errors.Is(err, context.Canceled) {
		return context.Canceled
	}
	if errors.Is(ctx.Err(), context.DeadlineExceeded) || errors.Is(err, context.DeadlineExceeded) || os.IsTimeout(err) {
		return errors.New("GitHub hat zu lange nicht geantwortet. Bitte erneut versuchen.")
	}
	var ce *tls.CertificateVerificationError
	if errors.As(err, &ce) {
		return errors.New("Das HTTPS-Zertifikat von GitHub konnte nicht geprüft werden. Windows-Uhrzeit und Zertifikate prüfen.")
	}
	return errors.New("GitHub ist nicht erreichbar oder die Übertragung wurde unterbrochen. Internetverbindung und Proxy prüfen.")
}

func (s updateSource) get(ctx context.Context, path string, limit int64) (*http.Response, error) {
	req, err := http.NewRequestWithContext(ctx, http.MethodGet, updateBase+path, nil)
	if err != nil {
		return nil, badManifest
	}
	req.Header.Set("Accept-Encoding", "identity")
	req.Header.Set("Cache-Control", "no-cache")
	req.Header.Set("User-Agent", "CM-StepControl-Setup/"+setupVersion)
	client := http.Client{Transport: s.transport, CheckRedirect: func(*http.Request, []*http.Request) error { return http.ErrUseLastResponse }}
	response, err := client.Do(req)
	if err != nil {
		return nil, updateError(ctx, err)
	}
	if response.StatusCode != http.StatusOK {
		response.Body.Close()
		switch response.StatusCode {
		case 404:
			return nil, errors.New("Die angeforderte Datei ist auf GitHub noch nicht verfügbar.")
		case 403, 429:
			return nil, errors.New("GitHub hat die Anfrage abgewiesen. Bitte später erneut versuchen.")
		}
		if response.StatusCode >= 300 && response.StatusCode < 400 {
			return nil, errors.New("GitHub hat umgeleitet. Aus Sicherheitsgründen wurde die Übertragung beendet.")
		}
		return nil, fmt.Errorf("GitHub meldet HTTP %d. Bitte später erneut versuchen.", response.StatusCode)
	}
	encoding := response.Header.Get("Content-Encoding")
	if response.ContentLength > limit || (encoding != "" && !strings.EqualFold(encoding, "identity")) {
		response.Body.Close()
		return nil, errors.New("GitHub meldet eine unerwartete Größe oder Kodierung. Übertragung abgebrochen.")
	}
	return response, nil
}

func (s updateSource) check(parent context.Context) (manifest, error) {
	ctx, cancel := context.WithTimeout(parent, 20*time.Second)
	defer cancel()
	r, err := s.get(ctx, updateIndex, maxIndex)
	if err != nil {
		return manifest{}, err
	}
	defer r.Body.Close()
	raw, err := io.ReadAll(io.LimitReader(r.Body, maxIndex+1))
	if err != nil || ctx.Err() != nil {
		return manifest{}, updateError(ctx, err)
	}
	if r.ContentLength >= 0 && int64(len(raw)) != r.ContentLength {
		return manifest{}, badManifest
	}
	return parseManifest(raw)
}

func verifySetup(path string, expected artifact) error {
	f, err := os.Open(path)
	if err != nil {
		return errors.New("Das gespeicherte Setup ist nicht lesbar.")
	}
	defer f.Close()
	h := sha256.New()
	n, err := io.Copy(h, io.LimitReader(f, expected.Size+1))
	if err != nil || n != expected.Size || hex.EncodeToString(h.Sum(nil)) != expected.SHA256 {
		return errors.New("Dateigröße oder SHA-256 stimmt nicht. Die Datei wird verworfen.")
	}
	// Nur ein GUI-Programm für Windows x64 akzeptieren. Dies ersetzt keine Signatur.
	var dos [64]byte
	var pe [96]byte
	le := binary.LittleEndian
	if _, err = f.ReadAt(dos[:], 0); err == nil && string(dos[:2]) == "MZ" {
		offset := int64(le.Uint32(dos[0x3c:]))
		if _, err = f.ReadAt(pe[:], offset); err == nil && offset >= 64 && string(pe[:4]) == "PE\x00\x00" &&
			le.Uint16(pe[4:]) == 0x8664 && le.Uint16(pe[24:]) == 0x20b && le.Uint16(pe[92:]) == 2 {
			return nil
		}
	}
	return errors.New("Die geprüfte Datei ist kein Windows-x64-Setup. Die Datei wird verworfen.")
}

type progressWriter struct {
	file          *os.File
	written, size int64
	percent       int
	report        func(int)
}

func (p *progressWriter) Write(b []byte) (int, error) {
	n, err := p.file.Write(b)
	p.written += int64(n)
	pct := int(95 * p.written / p.size)
	if pct > p.percent && pct <= 95 && p.report != nil {
		p.percent = pct
		p.report(pct)
	}
	return n, err
}

func (s updateSource) download(parent context.Context, m manifest, local string, progress func(int)) (string, error) {
	if err := m.validate(); err != nil {
		return "", err
	}
	if !m.newer() {
		return "", errors.New("Nur eine neuere stabile Version kann heruntergeladen werden.")
	}
	if !filepath.IsAbs(local) {
		return "", errors.New("Der lokale Benutzerordner ist nicht verfügbar.")
	}
	ctx, cancel := context.WithTimeout(parent, 3*time.Minute)
	defer cancel()
	// Der Dateiname wird aus der geprüften Version unabhängig vom Manifest gebildet.
	name := "CM-StepControl-" + m.Version + "-Setup.exe"
	r, err := s.get(ctx, name, m.Setup.Size)
	if err != nil {
		return "", err
	}
	defer r.Body.Close()
	if r.ContentLength >= 0 && r.ContentLength != m.Setup.Size {
		return "", errors.New("Die Dateigröße auf GitHub stimmt nicht mit der Versionsdatei überein.")
	}
	root := filepath.Join(local, "CM-StepControl", "Updates")
	if err = os.MkdirAll(root, 0700); err != nil {
		return "", errors.New("Der Updateordner konnte nicht angelegt werden. Schreibrechte prüfen.")
	}
	dir, err := os.MkdirTemp(root, m.Version+"-")
	if err != nil {
		return "", errors.New("Der Versionsordner konnte nicht angelegt werden.")
	}
	dst := filepath.Join(dir, name)
	part := dst + ".part"
	complete := false
	defer func() {
		if !complete {
			_ = os.Remove(part)
			_ = os.Remove(dir)
		}
	}()
	f, err := os.OpenFile(part, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0600)
	if err != nil {
		return "", errors.New("Die Datei konnte nicht zum Schreiben geöffnet werden.")
	}
	w := progressWriter{file: f, size: m.Setup.Size, report: progress}
	n, copyErr := io.Copy(&w, io.LimitReader(r.Body, m.Setup.Size+1))
	closeErr := f.Close()
	if ctx.Err() != nil {
		return "", updateError(ctx, ctx.Err())
	}
	if copyErr != nil {
		var disk *os.PathError
		if !errors.As(copyErr, &disk) {
			return "", updateError(ctx, copyErr)
		}
	}
	if copyErr != nil || closeErr != nil {
		return "", errors.New("Das Setup konnte nicht gespeichert werden. Speicherplatz und Schreibrechte prüfen.")
	}
	if n != m.Setup.Size {
		return "", errors.New("Die Übertragung ist unvollständig oder länger als angekündigt. Datei verworfen.")
	}
	if err = verifySetup(part, m.Setup); err != nil {
		return "", err
	}
	if runtime.GOOS == "windows" {
		// Die Internetherkunft für Windows-Sicherheitsprüfungen erhalten.
		zone := "[ZoneTransfer]\r\nZoneId=3\r\nHostUrl=" + updateBase + name + "\r\n"
		if err = os.WriteFile(part+":Zone.Identifier", []byte(zone), 0600); err != nil {
			return "", errors.New("Windows konnte die Internetherkunft nicht speichern. Bitte einen lokalen NTFS-Benutzerordner verwenden.")
		}
	}
	if ctx.Err() != nil {
		return "", updateError(ctx, ctx.Err())
	}
	if err = os.Rename(part, dst); err != nil {
		return "", errors.New("Die geprüfte Datei konnte nicht abgelegt werden. Windows-Sicherheit und Speicherplatz prüfen.")
	}
	complete = true
	return dst, nil
}

// Wird ausschließlich über den vorhandenen Win32-Ereigniskanal übergeben.
type onlineResult struct {
	release manifest
	path    string
	err     error
}
