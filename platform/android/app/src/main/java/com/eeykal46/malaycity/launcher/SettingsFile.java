// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/launcher/SettingsFile.java, Android 5.0+ (API 21).
// Tetapan launcher <-> SAMP/settings.ini. Padanan MCSettings.swift: nama kunci dan nilai lalai sama.
package com.eeykal46.malaycity.launcher;

import org.json.JSONException;
import org.json.JSONObject;

import java.io.File;
import java.io.IOException;
import java.util.Locale;

final class SettingsFile {
    /** kunci HTML, seksyen, kunci INI, jenis (i = nombor, b = ya / tidak), lalai. */
    private static final String[][] MAP = {
            {"fpsLimit", "gui", "FPSLimit", "i", "60"},
            {"fpsCounter", "gui", "fps", "b", "false"},
            {"cutout", "gui", "cutout", "b", "false"},
            {"radarRect", "gui", "radarrect", "b", "false"},
            {"chatLines", "gui", "ChatMaxMessages", "i", "6"},
            {"androidKeyboard", "gui", "androidkeyboard", "b", "false"},
            {"autoAim", "client", "autoaim", "b", "false"},
            {"firstPerson", "gui", "firstperson", "b", "true"},
            {"hpText", "gui", "hparmourtext", "b", "false"},
            {"voice", "gui", "VoiceChatEnable", "b", "true"},
    };

    private final File file;

    SettingsFile(File dataRoot) {
        file = new File(dataRoot, "SAMP/settings.ini");
    }

    private IniFile open() {
        String text = TextFiles.read(file);
        return IniFile.parse(text == null ? "" : text);
    }

    private static boolean parseBool(String value, boolean missing) {
        if (value == null) return missing;
        switch (value.trim().toLowerCase(Locale.ROOT)) {
            case "1": case "true": case "yes": case "on": return true;
            case "0": case "false": case "no": case "off": return false;
            default: return missing;
        }
    }

    synchronized JSONObject readAll() throws JSONException {
        IniFile ini = open();
        JSONObject out = new JSONObject();
        for (String[] m : MAP) {
            String raw = ini.get(m[1], m[2]);
            if (m[3].equals("b")) {
                out.put(m[0], parseBool(raw, Boolean.parseBoolean(m[4])));
                continue;
            }
            int value = Integer.parseInt(m[4]);
            try {
                if (raw != null) value = Integer.parseInt(raw.trim());
            } catch (NumberFormatException ignored) {
            }
            out.put(m[0], value);
        }
        return out;
    }

    /** true = kunci dikenali dan disimpan. */
    synchronized boolean set(String key, String value) {
        for (String[] m : MAP) {
            if (!m[0].equals(key)) continue;
            try {
                String text = m[3].equals("b") ? String.valueOf(parseBool(value, false))
                        : String.valueOf(Integer.parseInt(value.trim()));
                IniFile ini = open();
                ini.put(m[1], m[2], text);
                TextFiles.write(file, ini.write());
                return true;
            } catch (NumberFormatException | IOException e) {
                return false;
            }
        }
        return false;
    }

    synchronized String nick() {
        String name = open().get("client", "name");
        return name == null ? "" : name;
    }

    /** Sejurus sebelum game mula: HANYA nama. Alamat dan kata laluan server kekal dalam memori; kunci lama dipadam. */
    synchronized void writeClient(String nick) throws IOException {
        IniFile ini = open();
        ini.put("client", "name", nick);
        ini.remove("client", "host");
        ini.remove("client", "port");
        ini.remove("client", "password");
        TextFiles.write(file, ini.write());
    }
}
