/*
 * PasteUnlockFix - unlocks the hidden copy/paste feature in the PS Vita system
 * software, on exploit-based (h-encore) HENkaku setups as well as enso.
 *
 * Based on PasteUnlock v1.0 by GrapheneCt.
 *
 * Upstream installs a hook on SceShell's import of
 * sceSysmoduleLoadModuleInternalWithArg() and applies its ScePaf patches from
 * inside that hook, when SceShell loads ScePaf. SceShell does that once, while
 * booting, because its whole UI is built on ScePaf. On a non-permanent setup
 * taiHEN only shows up after SceShell has been running for a while, so the
 * hook is installed for an event that has already happened and never repeats:
 * the patches are never applied and the popup can never appear.
 *
 * ScePaf is resident by then, though, and taiInjectData patches resident
 * modules just fine, so this fork patches straight away when ScePaf is already
 * there and only falls back to upstream's hook when it is not (enso, where the
 * plugin really does load before the shell brings ScePaf up).
 */

#include <psp2/types.h>
#include <psp2/kernel/modulemgr.h>
#include <taihen.h>

#define SCE_SYSMODULE_INTERNAL_PAF 0x80000008

/* sceSysmoduleLoadModuleInternalWithArg, as imported by SceShell */
#define NID_SYSMODULE_LIB          0x03FCF19D
#define NID_LOAD_MODULE_INTERNAL   0xC3C26339

typedef struct {
	unsigned int offset;
	unsigned char data[4];
} PafPatch;

/*
 * Verbatim from upstream, which targets firmware 3.60/3.65. Nothing here
 * checks that the running ScePaf actually matches - see the README before
 * using this on any other firmware.
 */
static const PafPatch g_patches[] = {
	/* makes "Select" / "Select All" work properly */
	{ 0x136262, { 0x05, 0x22, 0x00, 0xBF } },
	{ 0x136252, { 0x52, 0xF0, 0x0D, 0x00 } },
	/* forces the copy/paste feature to be enabled everywhere */
	{ 0x131262, { 0x50, 0xF0, 0x01, 0x00 } },
	{ 0x13508C, { 0x50, 0xF0, 0x04, 0x00 } },
};

#define PATCH_COUNT (sizeof(g_patches) / sizeof(g_patches[0]))

static SceUID g_inject_id[PATCH_COUNT];
static tai_hook_ref_t g_hook_ref;
static SceUID g_hook_id = -1;

static int patch_paf(void)
{
	tai_module_info_t info;
	unsigned int i;

	info.size = sizeof(info);
	if (taiGetModuleInfo("ScePaf", &info) < 0)
		return -1;

	for (i = 0; i < PATCH_COUNT; i++) {
		g_inject_id[i] = taiInjectData(info.modid, 0, g_patches[i].offset,
					       g_patches[i].data, sizeof(g_patches[i].data));
	}

	return 0;
}

static int load_module_internal_patched(int id, SceSize args, void *argp, void *unk)
{
	int res = TAI_CONTINUE(int, g_hook_ref, id, args, argp, unk);

	if (res >= 0 && id == SCE_SYSMODULE_INTERNAL_PAF) {
		patch_paf();
		taiHookRelease(g_hook_id, g_hook_ref);
		g_hook_id = -1;
	}

	return res;
}

int module_start(SceSize args, const void *argp)
{
	unsigned int i;

	for (i = 0; i < PATCH_COUNT; i++)
		g_inject_id[i] = -1;

	if (patch_paf() == 0)
		return SCE_KERNEL_START_SUCCESS;

	g_hook_id = taiHookFunctionImport(&g_hook_ref, TAI_MAIN_MODULE,
					  NID_SYSMODULE_LIB, NID_LOAD_MODULE_INTERNAL,
					  load_module_internal_patched);

	return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, const void *argp)
{
	unsigned int i;

	if (g_hook_id >= 0)
		taiHookRelease(g_hook_id, g_hook_ref);

	for (i = 0; i < PATCH_COUNT; i++)
		if (g_inject_id[i] >= 0)
			taiInjectRelease(g_inject_id[i]);

	return SCE_KERNEL_STOP_SUCCESS;
}
