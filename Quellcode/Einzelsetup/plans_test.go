package main

import (
	"bytes"
	"crypto/sha256"
	"fmt"
	"os"
	"path/filepath"
	"testing"
)

func TestPlansByProfile(t *testing.T) {
	dir := filepath.Join(t.TempDir(), "Müller & Sohn #1")
	if err := os.Mkdir(dir, 0700); err != nil {
		t.Fatal(err)
	}
	html := []byte("<!doctype html><html lang=de><body>Schritt 1 · Anschlüsse prüfen</body></html>")
	digest := fmt.Sprintf("%x", sha256.Sum256(html))
	for _, tc := range []struct {
		profile driver
		name    string
	}{
		{unselected, "Anschlussplaene.html"},
		{watterott, "Anschlussplaene-watterott.html"},
		{bigtreetech, "Anschlussplaene-bigtreetech.html"},
		{uln2003, "Anschlussplaene-uln2003.html"},
		{-1, "Anschlussplaene.html"},
	} {
		t.Run(fmt.Sprintf("%d", tc.profile), func(t *testing.T) {
			target := filepath.Join(dir, "CM-StepControl", "Anschlussplaene", setupVersion, tc.name)
			for i := 0; i < 2; i++ {
				if i == 1 {
					if err := os.WriteFile(target, []byte("alter Inhalt"), 0600); err != nil {
						t.Fatal(err)
					}
				}
				got, err := preparePlans(dir, tc.profile, html, digest)
				if err != nil || got != target {
					t.Fatal(got, err)
				}
				data, err := os.ReadFile(got)
				if err != nil || !bytes.Equal(data, html) {
					t.Fatal("different document", err)
				}
			}
		})
	}
	entries, err := os.ReadDir(filepath.Join(dir, "CM-StepControl", "Anschlussplaene", setupVersion))
	if err != nil || len(entries) != 4 {
		t.Fatal("temporary files", entries, err)
	}
}

func TestPlansRejectInvalid(t *testing.T) {
	dir := t.TempDir()
	doc := []byte("<html></html>")
	want := fmt.Sprintf("%x", sha256.Sum256(doc))
	for _, tc := range []struct {
		name, base string
		data       []byte
		hash       string
	}{
		{"no_local", "", doc, want}, {"relative", "./data", doc, want},
		{"wrong_hash", dir, doc, ""}, {"modified", dir, []byte("<html>wrong</html>"), want},
		{"missing", dir, nil, fmt.Sprintf("%x", sha256.Sum256(nil))},
	} {
		t.Run(tc.name, func(t *testing.T) {
			if got, err := preparePlans(tc.base, watterott, tc.data, tc.hash); got != "" || err == nil {
				t.Fatal("accepted invalid document or destination")
			}
		})
	}
	if files, err := os.ReadDir(dir); err != nil || len(files) != 0 {
		t.Fatal("unexpected output", err)
	}
}

func TestPlansOutsideFolder(t *testing.T) {
	dir := t.TempDir()
	other := t.TempDir()
	if err := os.Symlink(other, filepath.Join(dir, "CM-StepControl")); err != nil {
		t.Skip(err)
	}
	doc := []byte("<html></html>")
	want := fmt.Sprintf("%x", sha256.Sum256(doc))
	if got, err := preparePlans(dir, unselected, doc, want); got != "" || err == nil {
		t.Fatal("accepted destination outside local user folder")
	}
	if files, err := os.ReadDir(other); err != nil || len(files) != 0 {
		t.Fatal("wrote outside root", err)
	}
}
