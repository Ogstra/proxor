package main

import (
	"context"
	"net"
	"net/http"
	"sync"

	"github.com/Ogstra/proxorlib/proxor_common"
	"github.com/Ogstra/proxorlib/proxor_log"
	box "github.com/sagernet/sing-box"
	"github.com/sagernet/sing-box/boxapi"
	boxmain "proxor_core/boxmain"
)

// instance is written by Start/Stop and read by concurrent gRPC calls (tests, stats, connections) and
// by the dial helpers, so every access goes through instanceMu. Start and Stop hold it for their whole
// run; readers take a snapshot with currentInstance.
var (
	instanceMu      sync.RWMutex
	instance        *box.Box
	instanceCtx     context.Context
	instance_cancel context.CancelFunc
)

func currentInstance() *box.Box {
	instanceMu.RLock()
	defer instanceMu.RUnlock()
	return instance
}

func setupCore(disableColor bool) {
	boxmain.SetDisableColor(disableColor)
	proxor_log.SetupLog(50*1024, "./proxor.log")
	// Do NOT set a platform log writer — sing-box logs via its regular logger
	// (stderr only). Using a platform writer caused
	// duplicate lines: once via the platform writer (stdout) and once via the
	// regular logger (stderr). Thunder uses the same approach.
	proxor_common.GetCurrentInstance = func() interface{} {
		if i := currentInstance(); i != nil {
			return i
		}
		return nil // an untyped nil, not a nil *box.Box in an interface
	}
	proxor_common.DialContext = func(ctx context.Context, specifiedInstance interface{}, network, addr string) (net.Conn, error) {
		if i, ok := specifiedInstance.(*box.Box); ok {
			return boxapi.DialContext(ctx, i, network, addr)
		}
		if i := currentInstance(); i != nil {
			return boxapi.DialContext(ctx, i, network, addr)
		}
		return proxor_common.DialContextSystem(ctx, network, addr)
	}
	proxor_common.DialUDP = func(ctx context.Context, specifiedInstance interface{}) (net.PacketConn, error) {
		if i, ok := specifiedInstance.(*box.Box); ok {
			return boxapi.DialUDP(ctx, i)
		}
		if i := currentInstance(); i != nil {
			return boxapi.DialUDP(ctx, i)
		}
		return proxor_common.DialUDPSystem(ctx)
	}
	proxor_common.CreateProxyHttpClient = func(specifiedInstance interface{}) *http.Client {
		if i, ok := specifiedInstance.(*box.Box); ok {
			return boxapi.CreateProxyHttpClient(i)
		}
		return boxapi.CreateProxyHttpClient(currentInstance())
	}
}
