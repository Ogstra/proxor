package grpc_server

import (
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"
	"time"
)

func TestGetBetweenStr(t *testing.T) {
	for _, c := range []struct{ in, want string }{
		{"fl=1\nip=203.0.113.7\nts=2\n", "203.0.113.7"},
		{"ip=203.0.113.7", "203.0.113.7"},
		{"", ""}, // an empty reply crashed the core
		{"<html>blocked</html>", ""},
	} {
		if got := getBetweenStr(c.in, "ip=", "\n"); got != c.want {
			t.Errorf("%q: got %q, want %q", c.in, got, c.want)
		}
	}
}

func TestDownloadSpeed(t *testing.T) {
	server := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		switch r.URL.Path {
		case "/missing":
			http.NotFound(w, r)
		case "/silent":
			w.(http.Flusher).Flush()
			<-r.Context().Done()
		case "/endless":
			for r.Context().Err() == nil {
				w.Write(make([]byte, 64*KiB))
				time.Sleep(5 * time.Millisecond)
			}
		default:
			w.Write(make([]byte, MiB))
		}
	}))
	defer server.Close()

	speed := func(url string) string { return downloadSpeed(server.Client(), url, 300*time.Millisecond) }
	for _, path := range []string{"/file", "/endless"} {
		if got := speed(server.URL + path); !strings.HasSuffix(got, "MiB/s") {
			t.Errorf("%s: got %q, want a speed", path, got)
		}
	}
	if got := speed(server.URL + "/missing"); got != "Error" {
		t.Errorf("404: got %q", got)
	}
	if got := speed(server.URL + "/silent"); got != "Timeout" {
		t.Errorf("no data: got %q", got)
	}
	if got := speed("http://bad url/%zz"); got != "Error" { // a nil request crashed the core
		t.Errorf("bad url: got %q", got)
	}
}
