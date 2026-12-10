package proxor_common

import (
	"context"
	"net"
	"net/http"
)

var Version_v2ray = "N/A"
var Version_proxor = "N/A"

// Commit_proxor is the full git commit this build was made from (set with -ldflags -X by the release
// build; empty for local and source-tarball builds). The updater uses it to notice a rebuild that
// reuses the installed version number.
var Commit_proxor = ""

var Debug bool

// platform

var RunMode int

const (
	RunMode_Other = iota
	RunMode_ProxorCore
	RunMode_ProxorAndroid
)

// proxy (if specifiedInstance==nil, access without proxy)

var GetCurrentInstance func() interface{}

var DialContext func(ctx context.Context, specifiedInstance interface{}, network, addr string) (net.Conn, error)

// DialUDP core bug?
var DialUDP func(ctx context.Context, specifiedInstance interface{}) (net.PacketConn, error)

var CreateProxyHttpClient func(specifiedInstance interface{}) *http.Client

// no proxy

var NetDialer = &net.Dialer{}

func DialContextSystem(ctx context.Context, network, addr string) (net.Conn, error) {
	return NetDialer.DialContext(ctx, network, addr)
}

func DialUDPSystem(ctx context.Context) (net.PacketConn, error) {
	return net.ListenUDP("udp", &net.UDPAddr{})
}
