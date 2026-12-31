# Python 3, tools/layout_check/launcher_scripts.py: skrip yang launcher telefon pasang atas source/ui/launcher/index.html selepas ia siap, sama
# susunan dengan LauncherActivity.sharedScripts (Android) dan MCSharedScripts (iOS). Untuk ujian halaman (layout_check, demo/check_launcher).
import pathlib

SHARED = pathlib.Path(__file__).resolve().parents[2] / "platform/shared/launcher"


def phone():
    rows, voice, hide, samp = ((SHARED / f"{n}.js").read_text(encoding="utf-8") for n in ("setting_rows", "voice_settings", "hide_settings", "samp_settings"))
    return f'{rows}\n{voice}\n{hide}\nmcHideSettings(["firstPerson"], true);\nmcPhoneVoiceTab();\n{samp}\n'
