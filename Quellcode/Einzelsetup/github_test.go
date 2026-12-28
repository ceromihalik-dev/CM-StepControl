package main

import (
	"bytes"
	"context"
	"crypto/sha256"
	"crypto/tls"
	"encoding/binary"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"path/filepath"
	"strings"
	"testing"
	"time"
)

type fakeTransport func(*http.Request) (*http.Response, error)

func (f fakeTransport) RoundTrip(req *http.Request) (*http.Response, error) { return f(req) }

func httpResult(code int, b []byte) *http.Response {
	return &http.Response{StatusCode: code, Header: make(http.Header), Body: io.NopCloser(bytes.NewReader(b)), ContentLength: int64(len(b))}
}
func fixtureImage() []byte {
	d := make([]byte, 1024*1024)
	copy(d, "MZ")
	binary.LittleEndian.PutUint32(d[0x3c:], 128)
	copy(d[128:], "PE\x00\x00")
	binary.LittleEndian.PutUint16(d[128+4:], 0x8664)
	binary.LittleEndian.PutUint16(d[128+24:], 0x20b)
	binary.LittleEndian.PutUint16(d[128+92:], 2)
	return d
}
func fixtureManifest(raw []byte) manifest {
	return manifest{Schema: 1, Version: "1.10.5", Target: updateTarget, Notes: "Änderungen für die Pyramide",
		Setup: artifact{File: "CM-StepControl-1.10.5-Setup.exe", Size: int64(len(raw)), SHA256: fmt.Sprintf("%x", sha256.Sum256(raw))},
		CMU:   artifact{File: "CM-StepControl-1.10.5.cmu", Size: 500000, SHA256: strings.Repeat("a", 64)},
	}
}
func TestStableVersions(t *testing.T) {
	for _, v := range []string{setupVersion, "1.10.3", "1.10.2", "1.10.1", "1.9.0", "1.8.99", "0.250.3", "1.10.5", "1.9.1", "1.11.0", "2.0.0", "10.0.0"} {
		_, ok := stableVersion(v)
		got := manifest{Version: v}.newer()
		want := v == "1.10.5" || v == "1.11.0" || v == "2.0.0" || v == "10.0.0"
		if !ok || got != want {
			t.Fatalf("%s ok=%v newer=%v", v, ok, got)
		}
	}
	for _, s := range []string{"", "1.9", "1.9.0.0", "v1.9.1", "2.0.0-beta.3", "2.0.1+build", "1. 9.0", "1.10.5\n", "+2.3.4", "2.-1.4", "02.0.0", "1.9.01", "999999999.0.1", "4294967296.0.1", "1.2/../3.4"} {
		if _, ok := stableVersion(s); ok || (manifest{Version: s}).newer() {
			t.Fatalf("invalid version %q accepted", s)
		}
	}
}

func TestStrictManifest(t *testing.T) {
	m := fixtureManifest(fixtureImage())
	original, _ := json.Marshal(m)
	if got, err := parseManifest(original); err != nil || m != got {
		t.Fatalf("%v %v", got, err)
	}
	for _, tc := range []struct{ name, from, to string }{
		{"duplicate", "\"schema\":1", "\"schema\":1,\"schema\":1"},
		{"duplicate_nested", "\"size\":500000", "\"size\":500000,\"size\":500000"},
		{"missing_field", "\"schema\":1,", ""},
		{"wrong_case", "\"schema\"", "\"Schema\""},
		{"unknown_key", "\"schema\":1", "\"schema\":1,\"extra\":2"},
		{"unknown_artifact_key", "\"size\":500000", "\"size\":500000,\"url\":\"https://sample.invalid/\""},
		{"null_notes", "\"Änderungen für die Pyramide\"", "null"},
		{"bad_utf8", "Änderungen", string([]byte{0xff})},
		{"bidi", "Änderungen", "\\u202e"},
		{"missing_quote", "\"notes\"", "notes"},
		{"numeric_version", "\"1.10.5\"", "1100"},
		{"string_length", "\"size\":500000", "\"size\":\"500000\""},
		{"bad_schema", "\"schema\":1", "\"schema\":99"},
		{"other_board", updateTarget, "other"},
		{"oversize_notes", "Änderungen", strings.Repeat("ä", 501)},
		{"oversize_file", "\"size\":1048576", "\"size\":33554433"},
		{"empty_file", "\"size\":1048576", "\"size\":0"},
		{"oversize_cmu", "\"size\":500000", "\"size\":1048625"},
		{"bad_sha", m.Setup.SHA256, strings.Repeat("z", 64)},
		{"uppercase_sha", m.Setup.SHA256, strings.ToUpper(m.Setup.SHA256)},
		{"bad_cmu_sha", m.CMU.SHA256, "deadbeef"},
		{"alternate_installer", m.Setup.File, "CM-StepControl-1.11.0-Setup.exe"},
		{"alternate_firmware", m.CMU.File, "CM-StepControl-1.11.0.cmu"},
		{"path_traversal", m.Setup.File, "../" + m.Setup.File},
		{"external_url", m.Setup.File, "https://sample.invalid/" + m.Setup.File},
		{"alternate_stream", m.Setup.File, m.Setup.File + ":nested"},
	} {
		t.Run(tc.name, func(t *testing.T) {
			x := strings.Replace(string(original), tc.from, tc.to, 1)
			if x == string(original) {
				t.Fatal("fixture not changed")
			}
			if _, err := parseManifest([]byte(x)); err == nil {
				t.Fatal("invalid manifest accepted")
			}
		})
	}
	for _, raw := range [][]byte{nil, {}, []byte("[]"), append(bytes.Clone(original), original...), append(bytes.Clone(original), bytes.Repeat([]byte(" "), maxIndex)...)} {
		if _, err := parseManifest(raw); err == nil {
			t.Fatal("malformed document accepted")
		}
	}
	m.Notes = strings.Repeat("ä", 500)
	m.Setup.Size = maxSetup
	m.CMU.Size = maxCMU
	if err := m.validate(); err != nil {
		t.Fatal(err)
	}
}

func TestCheckThenDownload(t *testing.T) {
	blob := fixtureImage()
	m := fixtureManifest(blob)
	raw, _ := json.Marshal(m)
	var paths []string
	source := updateSource{fakeTransport(func(req *http.Request) (*http.Response, error) {
		if req.Method != "GET" || req.URL.Scheme != "https" || req.URL.Host != "raw.githubusercontent.com" || req.URL.User != nil || req.URL.RawQuery != "" || req.Header.Get("Authorization") != "" || req.Header.Get("Cookie") != "" || req.Body != nil {
			t.Fatal("unexpected request", req)
		}
		deadline, bounded := req.Context().Deadline()
		if !bounded || time.Until(deadline) > 3*time.Minute {
			t.Fatal("timeout missing")
		}
		paths = append(paths, req.URL.String())
		switch req.URL.String() {
		case "https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/updates/latest.json":
			if time.Until(deadline) > 20*time.Second {
				t.Fatal("index timeout")
			}
			return httpResult(200, raw), nil
		case "https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/CM-StepControl-1.10.5-Setup.exe":
			resp := httpResult(200, blob)
			resp.ContentLength = -1
			return resp, nil
		}
		t.Fatal("unexpected target", req.URL)
		return nil, nil
	})}
	ctx := context.Background()
	dir := t.TempDir()
	got, err := source.check(ctx)
	if err != nil || got != m || len(paths) != 1 {
		t.Fatal("unexpected index or automatic download", got, paths, err)
	}
	if entries, err := os.ReadDir(dir); err != nil || len(entries) != 0 {
		t.Fatal("check wrote files")
	}
	var last string
	for i := 0; i < 2; i++ {
		pct := 0
		f, err := source.download(ctx, got, dir, func(p int) {
			if p <= pct || p > 95 {
				t.Fatal("progress", p)
			}
			pct = p
		})
		if err != nil || pct != 95 || f == last || filepath.Base(f) != m.Setup.File || filepath.Dir(filepath.Dir(f)) != filepath.Join(dir, "CM-StepControl", "Updates") {
			t.Fatal("output", f, err)
		}
		data, err := os.ReadFile(f)
		if err != nil || !bytes.Equal(data, blob) {
			t.Fatal("download mismatch")
		}
		if last != "" {
			if _, err = os.Stat(last); err != nil {
				t.Fatal("previous download affected")
			}
		}
		last = f
	}
	if len(paths) != 3 {
		t.Fatal(paths)
	}
	tr := githubSource().transport.(*http.Transport)
	if tr.TLSClientConfig.InsecureSkipVerify || tr.TLSClientConfig.MinVersion < tls.VersionTLS12 || tr.TLSHandshakeTimeout <= 0 || tr.ResponseHeaderTimeout <= 0 || tr.MaxResponseHeaderBytes == 0 {
		t.Fatal("unsafe TLS policy")
	}
}

func TestRejectBadNetwork(t *testing.T) {
	m := fixtureManifest(fixtureImage())
	for _, code := range []int{204, 206, 301, 302, 307, 308, 403, 404, 429, 503} {
		t.Run(fmt.Sprint(code), func(t *testing.T) {
			calls := 0
			s := updateSource{fakeTransport(func(req *http.Request) (*http.Response, error) {
				calls++
				if calls > 2 {
					t.Fatal("followed redirect or retried")
				}
				response := httpResult(code, nil)
				response.Header.Set("Location", "https://sample.invalid/spoof")
				return response, nil
			})}
			if _, err := s.check(context.Background()); err == nil || calls != 1 {
				t.Fatal(code, calls, err)
			}
			if _, err := s.download(context.Background(), m, t.TempDir(), nil); err == nil || calls != 2 {
				t.Fatal(code, calls, err)
			}
		})
	}
	for _, name := range []string{"deadline", "canceled", "offline", "oversize", "chunked_oversize", "bad_encoding", "short_response"} {
		t.Run(name, func(t *testing.T) {
			s := updateSource{fakeTransport(func(req *http.Request) (*http.Response, error) {
				r := httpResult(200, bytes.Repeat([]byte(" "), maxIndex+1))
				switch name {
				case "deadline", "canceled":
					<-req.Context().Done()
					return nil, req.Context().Err()
				case "offline":
					return nil, errors.New("offline")
				case "chunked_oversize":
					r.ContentLength = -1
				case "bad_encoding":
					r.ContentLength = 10
					r.Header.Set("Content-Encoding", "gzip")
				case "short_response":
					r = httpResult(200, []byte("{}"))
					r.ContentLength = 10
				}
				return r, nil
			})}
			ctx, cancel := context.WithTimeout(context.Background(), 30*time.Millisecond)
			defer cancel()
			if name == "canceled" {
				cancel()
			}
			if _, err := s.check(ctx); err == nil {
				t.Fatal("invalid response accepted")
			} else if name == "canceled" && !errors.Is(err, context.Canceled) {
				t.Fatal(err)
			}
		})
	}
}

func TestIncompleteDownloadsRemoved(t *testing.T) {
	for _, name := range []string{"sha256", "truncated", "long", "size", "wrong_pe", "wrong_cpu", "canceled"} {
		t.Run(name, func(t *testing.T) {
			dir := t.TempDir()
			blob := fixtureImage()
			if name == "wrong_pe" {
				blob[0] = 0
			}
			if name == "wrong_cpu" {
				blob[128+4] = 0
			}
			m := fixtureManifest(blob)
			switch name {
			case "sha256":
				blob[len(blob)-1] ^= 1
			case "truncated", "size":
				blob = blob[:len(blob)-3]
			case "long":
				blob = append(blob, 1, 2, 3)
			}
			s := updateSource{fakeTransport(func(req *http.Request) (*http.Response, error) {
				r := httpResult(200, blob)
				if name != "size" {
					r.ContentLength = -1
				}
				return r, nil
			})}
			ctx, cancel := context.WithCancel(context.Background())
			defer cancel()
			path, err := s.download(ctx, m, dir, func(int) {
				if name == "canceled" {
					cancel()
				}
			})
			if err == nil || path != "" {
				t.Fatal("invalid file saved", path)
			}
			folders, err := os.ReadDir(filepath.Join(dir, "CM-StepControl", "Updates"))
			if err != nil && !os.IsNotExist(err) || len(folders) > 0 {
				t.Fatal("temporary file left behind", folders, err)
			}
		})
	}
}

func TestRefuseBeforeNetwork(t *testing.T) {
	s := updateSource{fakeTransport(func(req *http.Request) (*http.Response, error) { t.Fatal("unexpected connection"); return nil, nil })}
	m := fixtureManifest(fixtureImage())
	if _, err := s.download(context.Background(), m, "relative", nil); err == nil {
		t.Fatal("relative path accepted")
	}
	for _, v := range []string{setupVersion, "1.10.3", "1.10.2", "1.10.1", "1.9.0", "1.8.0", "9.0.0-beta", "9.0.0/.."} {
		m.Version = v
		m.Setup.File = "CM-StepControl-" + v + "-Setup.exe"
		m.CMU.File = "CM-StepControl-" + v + ".cmu"
		if _, err := s.download(context.Background(), m, t.TempDir(), nil); err == nil {
			t.Fatal("unexpected download", v)
		}
	}
}
