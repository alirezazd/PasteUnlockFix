# PasteUnlockFix

The PS Vita has a copy/paste feature in its system software that Sony left
disabled. [PasteUnlock](https://github.com/GrapheneCt/PasteUnlock) by GrapheneCt
turns it on — but only on a permanently-hacked (ensō) console. This fork makes
it work on exploit-based setups too, where HENkaku is re-activated by running
h-encore after every boot.

## Why upstream can't work without ensō

Upstream is short enough to quote in full:

```c
int module_start(SceSize args, const void *argp)
{
    hook_id = taiHookFunctionImport(&hook_ref, TAI_MAIN_MODULE,
                                    0x03FCF19D, 0xC3C26339,
                                    sceSysmoduleLoadModuleInternalWithArg_patched);
    return SCE_KERNEL_START_SUCCESS;
}

int sceSysmoduleLoadModuleInternalWithArg_patched(id, ...)
{
    int res = TAI_CONTINUE(...);
    if (res >= 0 && id == 0x80000008) {   /* ScePaf */
        taiInjectData(...);               /* the four patches */
        taiHookRelease(hook_id, hook_ref);
    }
    return res;
}
```

The plugin does nothing by itself. It waits for SceShell to load **ScePaf**, the
framework the system UI is drawn with, and patches ScePaf at that moment.

SceShell loads ScePaf once, while booting, and never again — its entire LiveArea
is built on it. With ensō the plugin is present before that happens, so the hook
catches it. Without ensō, taiHEN appears only when you run h-encore, minutes
after the shell came up: taiHEN injects the plugin into the running SceShell with
`ksceKernelLoadStartModuleForPid`, `module_start` runs and installs a hook for an
event that already happened and will never repeat. The four patches are never
applied, so the popup can never appear — anywhere, in any app, no matter how
correct the installation is.

## What this fork changes

ScePaf is already resident by the time the plugin loads, and `taiInjectData`
patches resident modules perfectly well, so `module_start` patches it directly
and only falls back to upstream's hook when ScePaf is genuinely not up yet.
One build therefore covers both setups:

| setup | ScePaf at `module_start` | path taken |
| --- | --- | --- |
| h-encore | already loaded | patch immediately |
| ensō | not yet loaded | install hook, patch on load |

The patch offsets and bytes are unchanged from upstream.

## Build

```sh
./setup-toolchain.sh   # ~105 MB, one time, everything lands in toolchain/
./build.sh             # -> build/PasteUnlockFix.suprx
```

Nothing is installed system-wide. `toolchain/` holds the open-source
[VitaSDK](https://vitasdk.org) plus taiHEN's headers and stub libraries, and is
git-ignored — `setup-toolchain.sh` recreates it. If you keep a packed copy of a
finished `toolchain/` somewhere, `VITASDK_CACHE=/path/to/archives
./setup-toolchain.sh` unpacks that instead of downloading again.

Upstream builds against Sony's proprietary SDK; this fork is ported to VitaSDK,
which is why `CMakeLists.txt` and `exports.yml` differ from upstream's.

## Install

Copy `build/PasteUnlockFix.suprx` to `ur0:tai/` and add it under `*main`:

```
*main
ur0:tai/PasteUnlockFix.suprx
```

Remove any existing `PasteUnlock.suprx` line — running both patches the same
bytes twice. Reboot and re-run h-encore.

## Use

Press and hold a finger on **existing text** until the magnifier zooms in, then
lift your finger. The copy/paste popup opens on release. An empty field gives
nothing to select, so test somewhere with text in it.

## Firmware, risk, recovery

The offsets are hardcoded for **3.60 / 3.65** and nothing verifies that the
running ScePaf matches them before writing. That is upstream's design and it is
fine on the firmware it targets, but on anything else these four writes land in
the middle of unrelated code. Do not use this on other firmware without checking
the offsets first.

The patched code only runs in text-selection paths, so a bad patch would surface
when you use a text field rather than at boot. If the shell does misbehave: a
reboot always returns a completely stock console, because no plugin loads until
h-encore runs. From there, re-run h-encore and delete the config line with
VitaShell before touching any text field.

Note that taiHEN's hold-L-to-skip-plugins recovery is checked when a *process
starts*, so it covers ensō boots; on h-encore the shell is already running when
plugins are injected, and it does not apply.

## Credits

Original plugin and all the reverse engineering by
[GrapheneCt](https://github.com/GrapheneCt/PasteUnlock). MIT licensed, see
`LICENSE`.
