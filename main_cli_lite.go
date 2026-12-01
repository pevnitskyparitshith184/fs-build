//go:build !web && fscan_lite

package main

import (
	"context"
	"os"
	"os/signal"
	"syscall"

	"github.com/shadow1ng/fscan/common"
	"github.com/shadow1ng/fscan/common/debug"
	"github.com/shadow1ng/fscan/common/i18n"
	"github.com/shadow1ng/fscan/core"
)

func main() {
	os.Exit(run())
}

func run() int {
	debug.Start()
	defer debug.Stop()

	var info common.HostInfo
	if err := common.Flag(&info); err != nil {
		if err == common.ErrMissingTarget {
			common.LogError(i18n.GetText("parse_error_target_empty"))
			return 1
		}
		common.LogError(i18n.Tr("param_error", err))
		return 1
	}

	flags := common.GetFlagVars()
	if flags.ListPlugins {
		common.LogError(i18n.GetText("parse_error_target_empty"))
		return 1
	}

	if err := common.ValidateExclusiveParams(&info); err != nil {
		common.LogError(i18n.Tr("error_generic", err))
		return 1
	}

	result, err := common.Initialize(&info)
	if err != nil {
		common.LogError(i18n.Tr("init_failed", err))
		return 1
	}

	sigChan := make(chan os.Signal, 1)
	signal.Notify(sigChan, os.Interrupt, syscall.SIGTERM)
	go func() {
		<-sigChan
		common.LogInfo(i18n.GetText("received_exit_signal"))
		_ = common.Cleanup()
		os.Exit(130)
	}()
	defer func() { _ = common.Cleanup() }()
	defer common.CloseLogger()

	if _, err := core.RunScan(context.Background(), *result.Info, result.Session); err != nil {
		common.LogError(i18n.Tr("error_generic", err))
		return 1
	}

	return 0
}