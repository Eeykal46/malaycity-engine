// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/launcher/IniFile.java, Android 5.0+ (API 21).
// Pembaca / penulis INI kecil untuk SAMP/settings.ini, tingkah laku sama dengan MCIni.swift: tiada escape, "kunci=nilai" tanpa ruang,
// susunan fail pemain dikekalkan.
package com.eeykal46.malaycity.launcher;

import java.util.ArrayList;
import java.util.List;

final class IniFile {
    private static final class Section {
        final String name;
        final List<String[]> items = new ArrayList<>();

        Section(String name) {
            this.name = name;
        }
    }

    private final List<Section> sections = new ArrayList<>();

    static IniFile parse(String text) {
        IniFile ini = new IniFile();
        for (String raw : text.split("\r\n|\n|\r")) {
            String line = raw.trim();
            if (line.isEmpty() || line.startsWith(";") || line.startsWith("#")) continue;
            if (line.startsWith("[") && line.endsWith("]")) {
                ini.sections.add(new Section(line.substring(1, line.length() - 1).trim()));
                continue;
            }
            int eq = line.indexOf('=');  // '=' pertama sahaja: nilai boleh ada '='
            if (eq < 0) continue;
            if (ini.sections.isEmpty()) ini.sections.add(new Section(""));
            ini.sections.get(ini.sections.size() - 1).items.add(
                    new String[] {line.substring(0, eq).trim(), line.substring(eq + 1).trim()});
        }
        return ini;
    }

    private Section find(String name) {
        for (Section s : sections) if (s.name.equals(name)) return s;
        return null;
    }

    String get(String section, String key) {
        for (Section s : sections)
            if (s.name.equals(section))
                for (String[] item : s.items) if (item[0].equals(key)) return item[1];
        return null;
    }

    void put(String section, String key, String value) {
        Section s = find(section);
        if (s == null) sections.add(s = new Section(section));
        for (String[] item : s.items)
            if (item[0].equals(key)) {
                item[1] = value;
                return;
            }
        s.items.add(new String[] {key, value});
    }

    void remove(String section, String key) {
        Section s = find(section);
        if (s == null) return;
        for (int i = s.items.size() - 1; i >= 0; i--) if (s.items.get(i)[0].equals(key)) s.items.remove(i);
    }

    String write() {
        StringBuilder out = new StringBuilder();
        for (Section s : sections) {
            if (!s.name.isEmpty()) out.append('[').append(s.name).append("]\n");
            for (String[] item : s.items) out.append(item[0]).append('=').append(item[1]).append('\n');
            out.append('\n');
        }
        return out.toString();
    }
}
