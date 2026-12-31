// C++17, platform/pc/launcher/launcher.h, Windows (PC). Tetingkap launcher: halaman source/ui/launcher (fail yang sama dengan telefon) lewat
// WebView2, dengan jambatan window.MCNative (page.js) di belakangnya. Padanan LauncherActivity.java dan MCBridge.swift.
//
// Semua fungsi: thread tetingkap. Semakan dan muat turun jalan satu demi satu dalam Worker; status server dan launcher.json dalam thread
// sendiri. Hasilnya balik ke thread tetingkap lewat Outbox.
#pragma once

#include "app_update.h"
#include "downloader.h"
#include "launcher_settings.h"
#include "web_layer.h"

#include <windows.h>

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace mcpc
{
class Worker  // satu thread, kerja satu demi satu
{
public:
    Worker() : thread_([this] { run(); }) {}
    ~Worker();  // yang menunggu dibuang, yang sedang jalan ditunggu
    void add(std::function<void()> job);

private:
    void run();

    std::mutex lock_;
    std::condition_variable wake_;
    std::deque<std::function<void()>> jobs_;
    bool stopping_ = false;
    std::thread thread_;
};

class Outbox  // kerja untuk thread tetingkap, dari mana-mana thread; tetingkap dah tutup = dibuang
{
public:
    void open(HWND window);
    void close();
    void post(std::function<void()> job);
    void run();

private:
    std::mutex lock_;
    HWND window_ = nullptr;
    std::vector<std::function<void()>> jobs_;
};

class Launcher
{
public:
    enum class End
    {
        None,
        Play,         // nama dan tetapan dah disimpan; tetingkap masih terbuka
        Closed,
        OtherFolder,  // folder data ditukar: buka semula program dengan folder baru
        Updated,      // app sendiri dah dikemas kini: buka semula program
        NoPage        // WebView2 ada tapi tak dapat membuka halaman
    };

    // data = folder data game dengan '/' di hujung. manifest = alamat senarai fail; launcher.json di folder hosting yang sama
    Launcher(Settings &settings, const std::string &data, const std::string &manifest, const std::string &fallback);
    ~Launcher();
    Launcher(const Launcher &) = delete;
    Launcher &operator=(const Launcher &) = delete;

    bool open();
    End run();  // sampai sesuatu dalam End berlaku; boleh dipanggil lagi selepas Play
    // Game tak boleh mula: beritahu pemain dan semak fail semula, kemudian run() lagi
    void refused(const std::string &why);
    // Kotak mesej launcher, sebaik halaman dibuka
    void tell(const char *title, const char *text);
    // Pautan samp://: server untuk PLAY kali ni sahaja, sampai pemain menukar alamat dalam tetapan. Tak disimpan
    void join(const std::string &address) { link_ = address; }
    const std::string &address() const { return link_.empty() ? settings_.address : link_; }
    bool samp() const { return settings_.samp || !link_.empty(); }
    GameServer server() const { return files_.server(); }

private:
    static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w, LPARAM l);
    LRESULT handle_message(UINT message, WPARAM w, LPARAM l);
    void place(bool first);
    void paint();

    void call(const std::string &function, const std::string &json);
    void emit(const char *event, const std::string &json);
    void later(const char *event, std::string json);  // mana-mana thread
    void refresh_settings();                          // getSettings() segerak dalam halaman
    std::string page_script() const;
    std::string settings_json() const;
    std::string state_json() const;

    void check();  // thread Worker
    void download(bool verify_all);
    void load_content();
    void show_content(const std::string &text);
    void query();
    void play(const std::string &name);
    void set(const std::string &key, const std::string &value);
    void pick_folder();
    void list_microphones();
    void test_microphone(bool on);
    void update_app();
    std::string game_config() const { return data_ + "SAMP/sa-mp.cfg"; }  // tetapan yang teras SA-MP baca sendiri (client_settings.h)

    Settings &settings_;
    const std::string data_, content_url_, device_;
    HWND window_ = nullptr;
    HICON logo_ = nullptr;
    double scale_ = 1;
    End end_ = End::None;
    std::string content_, message_, link_;
    bool loading_content_ = false, asking_server_ = false;
    std::atomic<bool> busy_{false}, updating_{false};
    const std::shared_ptr<Outbox> outbox_ = std::make_shared<Outbox>();
    WebLayer page_;
    Downloader files_;
    AppUpdate update_;
    Worker sound_;  // menyenaraikan mikrofon
    Worker work_;   // dua Worker di hujung: tamat dahulu, sebelum apa yang dipakainya dimusnahkan
};
}  // namespace mcpc
