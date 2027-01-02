// Objective-C, tools/ios_screen_check/screen_app.m, iPhone / iPad simulator (arm64, iOS 15+).
// App kecil untuk simulator: susunan paparan yang sama dengan MalayCity.app tanpa enjin GTA dan tanpa data game. Paparan GL
// (CAEAGLLayer, sifat sama dengan SDL2) dilukis dan dipapar dari thread sendiri, mcui SEBENAR (MCUiOverlay.swift + source/ui/mcui) di
// atasnya, atau halaman launcher sebenar. Jadi susun atur, takuk, bar rumah dan lutsinar disemak pada WebKit iOS sebenar di
// semua saiz iPhone (skrin hitam 23 Dis 2026 + arahan user: layout ikut skrin masing-masing).
//
//   ScreenCheck -job game|launcher     buka halaman, jalankan setiap keadaan dalam job.json (tools/layout_check --export), ukur, tulis
//                                      Documents/<job>.json (dinilai oleh tools/layout_check --judge)
//   ScreenCheck -state <name> [-present plain|after]   gambar "game" + satu keadaan mcui, untuk tangkapan skrin
//                                      (after = presentRenderbuffer:afterMinimumDuration:, dipakai build 154 yang gambarnya hitam)
// Log: Documents/log.txt.
#import <OpenGLES/EAGL.h>
#import <OpenGLES/ES2/gl.h>
#import <OpenGLES/ES2/glext.h>
#import <QuartzCore/QuartzCore.h>
#import <UIKit/UIKit.h>
#import <WebKit/WebKit.h>

void mc_ui_install(void *window);
void mc_ui_send(const char *ev, const char *json);
float mc_samp_platform_side_inset(void);

static NSString *documents(NSString *name)
{
    NSString *folder = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject;
    return [folder stringByAppendingPathComponent:name];
}
static void say(NSString *format, ...) NS_FORMAT_FUNCTION(1, 2);
static void say(NSString *format, ...)
{
    va_list a;
    va_start(a, format);
    NSString *line = [[NSString alloc] initWithFormat:format arguments:a];
    va_end(a);
    @synchronized([NSFileManager class])
    {
        FILE *f = fopen(documents(@"log.txt").fileSystemRepresentation, "a");
        if (f)
        {
            fprintf(f, "%s\n", line.UTF8String);
            fclose(f);
        }
    }
}
static NSString *argument(NSString *name)
{
    return [[NSUserDefaults standardUserDefaults] stringForKey:name];  // -name value
}

@interface GameView : UIView
@end
@implementation GameView
+ (Class)layerClass
{
    return [CAEAGLLayer class];
}
@end

@interface GameController : UIViewController
@end
@implementation GameController
- (void)loadView
{
    self.view = [[GameView alloc] initWithFrame:UIScreen.mainScreen.bounds];
}
- (UIInterfaceOrientationMask)supportedInterfaceOrientations
{
    return UIInterfaceOrientationMaskLandscape;
}
- (BOOL)prefersStatusBarHidden
{
    return YES;
}
- (BOOL)prefersHomeIndicatorAutoHidden
{
    return YES;
}
@end

// Warna "game": langit biru di atas, tanah hijau di bawah, bar putih bergerak. Semakan cari warna ni dalam tangkapan skrin.
static void draw_picture(int w, int h, unsigned frame)
{
    glViewport(0, 0, w, h);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0.35f, 0.60f, 0.90f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, w, h * 45 / 100);
    glClearColor(0.30f, 0.52f, 0.24f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glScissor((int)(frame * 8 % (unsigned)w), h * 45 / 100, w / 40, h / 60);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
}

static void start_game_picture(GameView *view, BOOL hold)
{
    CAEAGLLayer *layer = (CAEAGLLayer *)view.layer;
    view.contentScaleFactor = UIScreen.mainScreen.nativeScale;
    layer.opaque = YES;
    layer.drawableProperties = @{kEAGLDrawablePropertyRetainedBacking : @NO, kEAGLDrawablePropertyColorFormat : kEAGLColorFormatRGBA8};
    EAGLContext *context = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES2];
    if (!context)
    {
        say(@"no OpenGL ES context");
        return;
    }
    [EAGLContext setCurrentContext:context];
    GLuint fb, rb, depth;
    GLint w = 0, h = 0;
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glGenRenderbuffers(1, &rb);
    glBindRenderbuffer(GL_RENDERBUFFER, rb);
    [context renderbufferStorage:GL_RENDERBUFFER fromDrawable:layer];
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb);
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_WIDTH, &w);
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_HEIGHT, &h);
    glGenRenderbuffers(1, &depth);
    glBindRenderbuffer(GL_RENDERBUFFER, depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8_OES, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    glBindRenderbuffer(GL_RENDERBUFFER, rb);
    say(@"GL %s, picture %dx%d, status %#x, present %@", (const char *)glGetString(GL_RENDERER), w, h,
          glCheckFramebufferStatus(GL_FRAMEBUFFER), hold ? @"after a minimum duration" : @"plain");
    [EAGLContext setCurrentContext:nil];
    [NSThread detachNewThreadWithBlock:^{
        [EAGLContext setCurrentContext:context];
        for (unsigned frame = 0;; frame++)
        {
            @autoreleasepool
            {
                draw_picture(w, h, frame);
                GLubyte c[4] = {0};
                if (frame % 300 == 200)
                    glReadPixels(w / 2, h / 4, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, c);
                // 60 frame pertama present biasa, macam skrin muat dalam build 154
                const BOOL done = hold && frame >= 60 ? [context presentRenderbuffer:GL_RENDERBUFFER afterMinimumDuration:0.0125]
                                                      : [context presentRenderbuffer:GL_RENDERBUFFER];
                if (frame % 300 == 200)
                    say(@"frame %u: ground pixel %d %d %d, present %d, GL error %#x", frame, c[0], c[1], c[2], done,
                          glGetError());
                [NSThread sleepForTimeInterval:1.0 / 60.0];
            }
        }
    }];
}

@interface ScreenDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow *window;
@property(nonatomic, strong) NSDictionary *job;
@property(nonatomic, strong) NSMutableDictionary *measured;
@property(nonatomic, strong) WKWebView *web;
@end
@implementation ScreenDelegate
static void later(double seconds, dispatch_block_t block)
{
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(seconds * NSEC_PER_SEC)), dispatch_get_main_queue(), block);
}
static WKWebView *web_view_in(UIView *view)
{
    if ([view isKindOfClass:[WKWebView class]])
        return (WKWebView *)view;
    for (UIView *v in view.subviews)
    {
        WKWebView *found = web_view_in(v);
        if (found)
            return found;
    }
    return nil;
}
- (UIView *)root
{
    return self.window.rootViewController.view;
}
// konfigurasi sama dengan LauncherViewController.swift
- (WKWebView *)openPage:(NSString *)page
{
    WKWebViewConfiguration *config = [WKWebViewConfiguration new];
    config.defaultWebpagePreferences.preferredContentMode = WKContentModeMobile;
    WKWebView *web = [[WKWebView alloc] initWithFrame:self.root.bounds configuration:config];
    web.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    web.scrollView.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
    [self.root addSubview:web];
    NSURL *assets = [NSBundle.mainBundle.bundleURL URLByAppendingPathComponent:@"assets" isDirectory:YES];
    [web loadFileURL:[assets URLByAppendingPathComponent:page] allowingReadAccessToURL:assets];
    return web;
}
- (void)run:(NSString *)js then:(void (^)(id))next
{
    [self.web evaluateJavaScript:js
               completionHandler:^(id result, NSError *error) {
                   if (error)
                       say(@"script error: %@ | %@", error.userInfo[@"WKJavaScriptExceptionMessage"], [js substringToIndex:MIN(js.length, 90)]);
                   next(result);
               }];
}
// tunggu halaman siap (mesin CI lambat): test = ungkapan JavaScript, cuba setiap 0.25 saat
- (void)wait:(NSString *)test tries:(int)left then:(dispatch_block_t)next
{
    [self.web evaluateJavaScript:[NSString stringWithFormat:@"document.readyState === 'complete' && (%@) ? 1 : 0", test]
               completionHandler:^(id ready, NSError *error) {
                   if ([ready isKindOfClass:[NSNumber class]] && [ready intValue])
                       return later(0.4, next);
                   if (left <= 0)
                   {
                       say(@"the page never became ready: %@", test);
                       return next();
                   }
                   later(0.25, ^{
                       [self wait:test tries:left - 1 then:next];
                   });
               }];
}
// satu keadaan demi satu; halaman game dimuat semula setiap kali (keadaan tak bercampur)
- (void)measure:(NSUInteger)index of:(NSString *)name
{
    NSDictionary *page = self.job[name];
    NSArray *states = page[@"states"];
    if (index >= states.count)
    {
        const UIEdgeInsets safe = self.window.safeAreaInsets;
        const CGSize size = self.window.bounds.size;
        NSDictionary *all = @{@"name" : UIDevice.currentDevice.name, @"ios" : UIDevice.currentDevice.systemVersion, @"page" : name,
                              @"w" : @(size.width), @"h" : @(size.height), @"left" : @(safe.left), @"right" : @(safe.right),
                              @"top" : @(safe.top), @"bottom" : @(safe.bottom), @"states" : self.measured};
        NSData *data = [NSJSONSerialization dataWithJSONObject:all options:0 error:nil];
        [data writeToFile:documents([name stringByAppendingString:@".json"]) atomically:YES];
        say(@"%@: %lu of %lu states measured", name, (unsigned long)self.measured.count, (unsigned long)states.count);
        return;
    }
    const BOOL fresh = [name isEqualToString:@"game"];
    if (fresh && index)
    {
        [self.web evaluateJavaScript:@"window.MC = undefined" completionHandler:nil];
        [self.web reload];
    }
    [self wait:fresh ? @"typeof MC !== 'undefined' && MC" : @"typeof S !== 'undefined' && S.screen === 'sMain' || S.settings" tries:120 then:^{
        [self run:fresh || !index ? page[@"setup"] : @"0"
             then:^(id a) {
                 [self run:states[index][1]
                      then:^(id b) {
                          later(1.0, ^{
                              [self run:page[@"measure"]
                                   then:^(id text) {
                                       NSData *json = [text isKindOfClass:[NSString class]] ? [text dataUsingEncoding:NSUTF8StringEncoding] : nil;
                                       id value = json ? [NSJSONSerialization JSONObjectWithData:json options:0 error:nil] : nil;
                                       if (value)
                                           self.measured[states[index][0]] = value;
                                       [self measure:index + 1 of:name];
                                   }];
                          });
                      }];
             }];
    }];
}
- (void)started
{
    const UIEdgeInsets safe = self.window.safeAreaInsets;
    const CGSize size = self.window.bounds.size;
    say(@"%@ iOS %@, %.0fx%.0f points, safe area left %.0f right %.0f top %.0f bottom %.0f, %ld Hz", UIDevice.currentDevice.name,
        UIDevice.currentDevice.systemVersion, size.width, size.height, safe.left, safe.right, safe.top, safe.bottom,
        (long)UIScreen.mainScreen.maximumFramesPerSecond);
    NSData *data = [NSData dataWithContentsOfURL:[NSBundle.mainBundle URLForResource:@"job" withExtension:@"json"]];
    self.job = data ? [NSJSONSerialization JSONObjectWithData:data options:0 error:nil] : nil;
    self.measured = [NSMutableDictionary new];
    NSString *name = argument(@"job"), *state = argument(@"state");
    if ([name isEqualToString:@"launcher"])
    {
        self.web = [self openPage:self.job[name][@"file"]];
        // sampai skrin utama (pembuka ~3 saat dalam app sebenar)
        [self wait:@"typeof S !== 'undefined'" tries:120 then:^{
            [self run:@"S = undefined; location.hash = 'main'; location.reload(); 0"
                 then:^(id r) {
                     later(1.0, ^{
                         [self wait:@"typeof S !== 'undefined' && S && S.screen === 'sMain'" tries:160 then:^{
                             [self measure:0 of:name];
                         }];
                     });
                 }];
        }];
        return;
    }
    if (!name)
        start_game_picture((GameView *)self.root, [argument(@"present") isEqualToString:@"after"]);
    mc_ui_install((__bridge void *)self.window);
    self.web = web_view_in(self.root);
    later(2.0, ^{
        say(@"side inset for GTA's buttons: %.4f of the width (safe area %.4f)", mc_samp_platform_side_inset(),
            MAX(safe.left, safe.right) / size.width);
        if (name)
        {
            [self measure:0 of:name];
            return;
        }
        for (NSArray *s in self.job[@"game"][@"states"])
            if ([s[0] isEqualToString:state])
                [self wait:@"typeof MC !== 'undefined' && MC" tries:120 then:^{
                    [self run:s[1]
                         then:^(id r) {
                             say(@"state %@ shown", state);
                         }];
                }];
    });
}
- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)options
{
    self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    self.window.rootViewController = [GameController new];
    [self.window makeKeyAndVisible];
    later(0.7, ^{
        [self started];
    });
    return YES;
}
@end

// ---- fungsi enjin yang Swift launcher + mcui panggil
void mc_log_text(const char *text)
{
    say(@"app: %s", text);
}
void mc_log(const char *format, ...)
{
    char text[700];
    va_list a;
    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    mc_log_text(text);
}
void mc_launcher_save(const char *data_folder, const char *name, const char *host, int port, const char *password,
                      const char *server_version, int samp)
{
}
void mc_launcher_save_address(const char *address)
{
}
int mc_samp_config_get(const char *path, const char *key, int missing)
{
    return missing;
}
int mc_samp_config_set(const char *path, const char *key, int value)
{
    return 1;
}
void mc_ui_receive(const char *ev, const char *args)
{
}

int main(int argc, char **argv)
{
    @autoreleasepool
    {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([ScreenDelegate class]));
    }
}
