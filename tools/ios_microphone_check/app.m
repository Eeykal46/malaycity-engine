// Objective-C, tools/ios_microphone_check/app.m, simulator iPhone (iOS 15+).
// App kecil. Dulu seperti dalam launcher (tab Voice): senarai mikrofon, rakaman ujian dimainkan, dan ujian mikrofon penuh. Kemudian seperti
// dalam game: bunyi "game" dimainkan dengan AudioQueue macam SDL2 (kategori Playback, 2 penimbal 2048 sampel, 44100 Hz stereo), kemudian
// mikrofon SEBENAR app (platform/ios/platform/MCMicrophone.swift + platform/shared/microphone/mc_microphone.cpp) dibuka dan ditutup tiga
// kali macam butang TALK. Diukur: bunyi game terus dimainkan masa sesi audio bertukar, sampel mikrofon sampai, dan sesi balik ke asal.
// Hasil dalam Documents/log.txt, baris terakhir "RESULT ok" atau "RESULT failed".
#import <AVFoundation/AVFoundation.h>
#import <AudioToolbox/AudioToolbox.h>
#import <UIKit/UIKit.h>
#include <math.h>
#include <stdarg.h>
#include <stdatomic.h>

#include "mc_microphone.h"

void mc_audio_device_opened(void);

static CFTimeInterval began;
static void say(NSString *line)
{
    @synchronized([NSFileManager class])
    {
        NSString *folder = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject;
        FILE *f = fopen([folder stringByAppendingPathComponent:@"log.txt"].fileSystemRepresentation, "a");
        if (f)
        {
            fprintf(f, "[%6.2f] %s\n", CACurrentMediaTime() - began, line.UTF8String);
            fclose(f);
        }
    }
}
void mc_log_text(const char *text)
{
    say(@(text));
}
void mc_log(const char *format, ...)
{
    va_list a;
    va_start(a, format);
    say([[NSString alloc] initWithFormat:@(format) arguments:a]);
    va_end(a);
}

// ---- bunyi game
static _Atomic int played;             // penimbal yang dimainkan
static _Atomic double last_played, longest;  // saat
static void play(void *user, AudioQueueRef queue, AudioQueueBufferRef buffer)
{
    const double now = CACurrentMediaTime(), gap = now - atomic_load(&last_played);
    if (atomic_load(&played) > 4 && gap > atomic_load(&longest))
        atomic_store(&longest, gap);
    atomic_store(&last_played, now);
    atomic_fetch_add(&played, 1);
    memset(buffer->mAudioData, 0, buffer->mAudioDataBytesCapacity);
    buffer->mAudioDataByteSize = buffer->mAudioDataBytesCapacity;
    AudioQueueEnqueueBuffer(queue, buffer, 0, NULL);
}
static BOOL start_game_sound(void)
{
    NSError *error = nil;
    AVAudioSession *session = AVAudioSession.sharedInstance;
    [session setCategory:AVAudioSessionCategoryPlayback mode:AVAudioSessionModeDefault
                 options:AVAudioSessionCategoryOptionMixWithOthers | AVAudioSessionCategoryOptionDuckOthers error:&error];
    if (![session setActive:YES error:&error])
    {
        say([NSString stringWithFormat:@"game sound: the session cannot start: %@", error]);
        return NO;
    }
    [session setPreferredSampleRate:44100 error:nil];
    AudioStreamBasicDescription d = {44100, kAudioFormatLinearPCM, kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked, 4, 1, 4, 2, 16, 0};
    AudioQueueRef queue = NULL;
    OSStatus status = AudioQueueNewOutput(&d, play, NULL, NULL, NULL, 0, &queue);
    for (int i = 0; status == noErr && i < 2; i++)
    {
        AudioQueueBufferRef buffer = NULL;
        status = AudioQueueAllocateBuffer(queue, 2048 * 4, &buffer);
        if (status == noErr)
            play(NULL, queue, buffer);
    }
    if (status == noErr)
        status = AudioQueueStart(queue, NULL);
    if (status != noErr)
    {
        say([NSString stringWithFormat:@"game sound: AudioQueue error %d", (int)status]);
        return NO;
    }
    mc_audio_device_opened();
    return YES;
}

// satu kali butang TALK ditekan selama tiga saat
static BOOL talk(int round, BOOL *heard)
{
    AVAudioSession *session = AVAudioSession.sharedInstance;
    atomic_store(&longest, 0.0);
    const int before = atomic_load(&played);
    const double pressed = CACurrentMediaTime();
    mc_microphone_start();
    const double returned = CACurrentMediaTime() - pressed;
    static short part[4800];
    double first = 0.0, waited = 0.0;
    long samples = 0;
    int loudest = 0, answer = 0;
    while ((waited = CACurrentMediaTime() - pressed) < 3.0 && answer >= 0)
    {
        while ((answer = mc_microphone_read(part, 4800)) > 0)
        {
            if (!samples)
                first = CACurrentMediaTime() - pressed;
            samples += answer;
            for (int i = 0; i < answer; i++)
                loudest = MAX(loudest, abs(part[i]));
        }
        [NSThread sleepForTimeInterval:0.01];
    }
    NSString *category = session.category;
    mc_microphone_stop();
    [NSThread sleepForTimeInterval:1.5];
    const int after = atomic_load(&played) - before;
    const double seconds = CACurrentMediaTime() - pressed;
    say([NSString stringWithFormat:@"round %d: press took %.0f ms, first sample after %.0f ms, %.2f s of sound, loudest %d%%, session %@ -> %@", round,
                                   returned * 1000, first * 1000, samples / 48000.0, loudest * 100 / 32768, category, session.category]);
    say([NSString stringWithFormat:@"round %d: game sound %.0f%% of normal, longest silence %.0f ms", round,
                                   after * 2048.0 / 44100.0 / seconds * 100.0, atomic_load(&longest) * 1000]);
    if (samples)
        *heard = YES;
    BOOL ok = returned < 0.1 && [session.category isEqualToString:AVAudioSessionCategoryPlayback] &&
              session.categoryOptions == AVAudioSessionCategoryOptionMixWithOthers;
    if (samples)  // Mac tanpa mikrofon: cuma sesi yang dinilai
        ok = ok && samples > 48000 && [category isEqualToString:AVAudioSessionCategoryPlayAndRecord] && atomic_load(&longest) < 1.5 && after > 0;
    return ok;
}

// ---- launcher: tab Voice
void check_choose(const char *name);  // log.swift
void check_names(char *out, int size);

static _Atomic int test_state, listened, replayed, loudest_level, reports;
static void report(void *user, int state, int level)
{
    atomic_store(&test_state, state);
    atomic_fetch_add(&reports, 1);
    atomic_fetch_add(&listened, state == MC_MICROPHONE_TEST_LISTENING);
    atomic_fetch_add(&replayed, state == MC_MICROPHONE_TEST_PLAYING);
    atomic_store(&loudest_level, MAX(atomic_load(&loudest_level), level));
}

static BOOL voice_tab(void)
{
    AVAudioSession *session = AVAudioSession.sharedInstance;
    NSString *before = session.category;
    char names[400];
    check_names(names, sizeof(names));
    say([NSString stringWithFormat:@"voice tab: microphones \"%s\", session %@ -> %@", names, before, session.category]);
    BOOL ok = names[0] && [session.category isEqualToString:before];

    static short tone[96000];  // dua saat
    for (int i = 0; i < 96000; i++)
        tone[i] = (short)(3000.0 * sin(i * 2.0 * M_PI * 440.0 / 48000.0));
    double from = CACurrentMediaTime();
    const int started = mc_microphone_playback_start(tone, 96000);
    int at = 0, last = -1, back = 0;
    while (started && (at = mc_microphone_playback_position()) < 96000 && CACurrentMediaTime() - from < 6.0)
    {
        back += at < last;
        last = at;
        [NSThread sleepForTimeInterval:0.02];
    }
    const double took = CACurrentMediaTime() - from;
    mc_microphone_playback_stop();
    say([NSString stringWithFormat:@"voice tab: two seconds of sound played in %.2f s, position %d, went back %d times", took, at, back]);
    ok = ok && started && at == 96000 && back == 0 && took > 1.9 && took < 3.5;

    for (int again = 0; again < 2; again++)  // kali kedua dengan mikrofon yang dipilih, dan dihentikan di tengah jalan
    {
        atomic_store(&listened, 0);
        atomic_store(&replayed, 0);
        atomic_store(&test_state, -1);
        from = CACurrentMediaTime();
        if (again)
            check_choose(names);
        mc_microphone_test_start(100, report, NULL);
        const double most = again ? 2.5 : 14.0;
        while (CACurrentMediaTime() - from < most && atomic_load(&test_state) != MC_MICROPHONE_TEST_OFF && atomic_load(&test_state) != MC_MICROPHONE_TEST_FAILED)
            [NSThread sleepForTimeInterval:0.02];
        const double stopping = CACurrentMediaTime();
        mc_microphone_test_stop(1);
        const double waited = CACurrentMediaTime() - stopping;
        const int seen = atomic_load(&reports), end = atomic_load(&test_state);
        [NSThread sleepForTimeInterval:0.8];
        say([NSString stringWithFormat:@"voice tab: test %d ended as %d after %.1f s (waited %.0f ms), %d reports listening, %d playing, loudest %d of 100, session %@",
                                       again + 1, end, stopping - from, waited * 1000, atomic_load(&listened), atomic_load(&replayed), atomic_load(&loudest_level), session.category]);
        ok = ok && waited < 0.5 && atomic_load(&reports) == seen && (end == MC_MICROPHONE_TEST_OFF || end == MC_MICROPHONE_TEST_FAILED) &&
             [session.category isEqualToString:AVAudioSessionCategoryPlayback] && mc_microphone_closed();
        if (!again && end == MC_MICROPHONE_TEST_OFF)
            ok = ok && atomic_load(&listened) > 50 && atomic_load(&replayed) > 50;
    }
    check_choose("");
    return ok;
}

@interface CheckDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow *window;
@end
@implementation CheckDelegate
- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)options
{
    self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    self.window.rootViewController = [UIViewController new];
    [self.window makeKeyAndVisible];
    began = CACurrentMediaTime();
    [NSThread detachNewThreadWithBlock:^{
        [NSThread sleepForTimeInterval:1.0];
        say([NSString stringWithFormat:@"microphone: present %d, permission %d (3 = allowed)", mc_microphone_present(), mc_microphone_permission()]);
        BOOL ok = voice_tab(), heard = NO;
        ok = start_game_sound() && ok;
        [NSThread sleepForTimeInterval:1.5];
        say([NSString stringWithFormat:@"game sound: %d buffers played before the first press", atomic_load(&played)]);
        for (int round = 1; round <= 3; round++)
            ok = talk(round, &heard) && ok;
        if (!heard)
            say(@"no sample came: this Mac has no microphone for the simulator, only the session was checked");
        say(ok ? @"RESULT ok" : @"RESULT failed");
    }];
    return YES;
}
@end

int main(int argc, char **argv)
{
    @autoreleasepool
    {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([CheckDelegate class]));
    }
}
