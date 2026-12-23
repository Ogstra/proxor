//go:build with_clash_api

package main

import (
	"bufio"
	"context"
	"encoding/json"
	"fmt"
	"net"
	"net/http"
	"testing"
	"time"

	"grpc_server/gen"
)

func freePort(t *testing.T) int {
	t.Helper()
	l, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	defer l.Close()
	return l.Addr().(*net.TCPAddr).Port
}

func listedConnections(t *testing.T, srv *server) int {
	t.Helper()
	resp, err := srv.ListConnections(context.Background(), &gen.EmptyReq{})
	if err != nil {
		t.Fatal(err)
	}
	if resp.GetConnectionStatisticsJson() == "" {
		return 0
	}
	var items []map[string]any
	if err := json.Unmarshal([]byte(resp.GetConnectionStatisticsJson()), &items); err != nil {
		t.Fatal(err)
	}
	return len(items)
}

// A latency test creates its own short-lived instance; the connections of the running one must stay listed.
func TestListConnectionsSurvivesLatencyTests(t *testing.T) {
	target, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	defer target.Close()
	go func() {
		for {
			c, err := target.Accept()
			if err != nil {
				return
			}
			defer c.Close()
		}
	}()

	proxyPort := freePort(t)
	srv := &server{}
	started, _ := srv.Start(context.Background(), &gen.LoadConfigReq{CoreConfig: fmt.Sprintf(`{
		"log": {"disabled": true},
		"experimental": {"clash_api": {"external_controller": "127.0.0.1:%d"}},
		"inbounds": [{"type": "mixed", "listen": "127.0.0.1", "listen_port": %d}],
		"outbounds": [{"type": "direct", "tag": "direct"}]
	}`, freePort(t), proxyPort)})
	if started.GetError() != "" {
		t.Fatal(started.GetError())
	}
	defer srv.Stop(context.Background(), &gen.EmptyReq{})

	client, err := net.Dial("tcp", fmt.Sprintf("127.0.0.1:%d", proxyPort))
	if err != nil {
		t.Fatal(err)
	}
	defer client.Close()
	client.SetDeadline(time.Now().Add(5 * time.Second))
	fmt.Fprintf(client, "CONNECT %s HTTP/1.1\r\nHost: %s\r\n\r\n", target.Addr(), target.Addr())
	reply, err := http.ReadResponse(bufio.NewReader(client), nil)
	if err != nil || reply.StatusCode != http.StatusOK {
		t.Fatalf("CONNECT: %v %v", reply, err)
	}
	// The proxy answers CONNECT before the connection reaches the tracker.
	for deadline := time.Now().Add(3 * time.Second); listedConnections(t, srv) == 0 && time.Now().Before(deadline); {
		time.Sleep(10 * time.Millisecond)
	}
	if got := listedConnections(t, srv); got != 1 {
		t.Fatalf("before any test: %d connections, want 1", got)
	}

	for name, config := range map[string]string{
		"working config": `{"log": {"disabled": true}, "outbounds": [{"type": "direct"}]}`,
		"broken config":  `{"log": {"disabled": true}, "outbounds": [{"type": "direct", "detour": "missing"}]}`,
	} {
		srv.Test(context.Background(), &gen.TestReq{
			Mode: gen.TestMode_UrlTest, Url: "http://127.0.0.1:1/", Timeout: 500,
			Config: &gen.LoadConfigReq{CoreConfig: config},
		})
		if got := listedConnections(t, srv); got != 1 {
			t.Errorf("after a latency test with a %s: %d connections, want 1", name, got)
		}
	}
}
