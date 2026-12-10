package grpc_server

import (
	"strings"
	"testing"

	"github.com/Ogstra/proxorlib/proxor_common"
)

func TestSameVersionRebuildIsOfferedOnlyForAnotherCommit(t *testing.T) {
	installed := strings.Repeat("a", 40)
	rebuilt := strings.Repeat("b", 40)
	old := proxor_common.Commit_proxor
	t.Cleanup(func() { proxor_common.Commit_proxor = old })

	release := func(target string) []githubRelease {
		return []githubRelease{{
			TagName:         "v1.6.17",
			TargetCommitish: target,
			Assets:          []githubReleaseAsset{{Name: "proxor-1.6.17-windows64.zip"}},
		}}
	}
	cases := []struct {
		name      string
		installed string
		target    string
		want      updateSelection
	}{
		{"other commit", installed, rebuilt, updateSelectionAvailable},
		{"same commit", installed, installed, updateSelectionCurrent},
		{"branch name target", installed, "main", updateSelectionCurrent},
		{"no embedded commit", "", rebuilt, updateSelectionCurrent},
	}
	for _, c := range cases {
		proxor_common.Commit_proxor = c.installed
		_, _, sel := matchingReleaseAsset(release(c.target), "proxor-1.6.17", []string{"windows64.zip"}, true)
		if sel != c.want {
			t.Errorf("%s: selection = %v, want %v", c.name, sel, c.want)
		}
	}
}
