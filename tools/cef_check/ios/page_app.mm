// Objective-C++, tools/cef_check/ios/page_app.mm, simulator iPhone / iPad (iOS 15+).
// App kecil untuk halaman CEF tanpa enjin GTA: lapisan SEBENAR app (MCUiOverlay.swift, MCWebPages.swift, mcui) di atas satu warna "game".
// Langkah ujian: ../phone_steps.h. Hasil: Documents/log.txt. Halaman dari ../site.py di Mac (-site http://...).
#import <UIKit/UIKit.h>
#import <WebKit/WebKit.h>

#include "../phone_steps.h"

extern "C" void mc_ui_install(void *window);

static UIWindow *Window;

static UIView *root(void)
{
    return Window.rootViewController.view;
}

static bool is_interface(UIView *view)
{
    return [((WKWebView *)view).URL.absoluteString containsString:@"mcui/index.html"];
}

void write_line(const char *line)
{
    static std::mutex hold;
    const std::lock_guard<std::mutex> k(hold);
    static FILE *file = fopen([NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject
                                  stringByAppendingPathComponent:@"log.txt"].fileSystemRepresentation, "w");
    fprintf(file, "%s\n", line);
    fflush(file);
}

Look look(double x, double y)
{
    __block Look out;
    dispatch_sync(dispatch_get_main_queue(), ^{
        const CGRect all = root().bounds;
        const CGPoint at = CGPointMake(x * all.size.width, y * all.size.height);
        UIGraphicsImageRendererFormat *format = [UIGraphicsImageRendererFormat preferredFormat];
        format.scale = 1;
        UIImage *image = [[[UIGraphicsImageRenderer alloc] initWithBounds:all format:format] imageWithActions:^(UIGraphicsImageRendererContext *) {
            [root() drawViewHierarchyInRect:all afterScreenUpdates:YES];
        }];
        unsigned char pixel[4] = {0};
        CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
        CGContextRef one = CGBitmapContextCreate(pixel, 1, 1, 8, 4, space, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
        CGContextTranslateCTM(one, -at.x, -(all.size.height - 1 - at.y));
        CGContextDrawImage(one, all, image.CGImage);
        CGContextRelease(one);
        CGColorSpaceRelease(space);
        out.r = pixel[0];
        out.g = pixel[1];
        out.b = pixel[2];
        out.owner = "game";
        for (UIView *v = [Window hitTest:at withEvent:nil]; v; v = v.superview)
            if ([v isKindOfClass:[WKWebView class]])
                out.owner = is_interface(v) ? "interface" : "page";
    });
    return out;
}

void end_web_process()
{
    dispatch_sync(dispatch_get_main_queue(), ^{
        const SEL kill = NSSelectorFromString(@"_killWebContentProcess");
        for (UIView *v in root().subviews)
            if ([v isKindOfClass:[WKWebView class]] && !is_interface(v) && [v respondsToSelector:kill])
                ((void (*)(id, SEL))[v methodForSelector:kill])(v, kill);
    });
}

void screen_points(int &width, int &height)
{
    __block CGSize size;
    dispatch_sync(dispatch_get_main_queue(), ^{
        size = root().bounds.size;
    });
    width = (int)size.width;
    height = (int)size.height;
}

// Simulator tiada jari dari kod: sentuhan disemak lewat hitTest (Look::owner)
bool can_touch() { return false; }
void tap(double, double) {}
void type_text(const char *) {}
void press_back() {}
double keyboard_height() { return 0; }
int game_taps() { return 0; }
bool page_is_muted_inside() { return true; }

extern "C" {
// ---- fungsi enjin yang Swift launcher + mcui panggil
void mc_log_text(const char *line) { write_line((std::string("     ") + line).c_str()); }
void mc_log(const char *format, ...)
{
    char line[700];
    va_list a;
    va_start(a, format);
    vsnprintf(line, sizeof(line), format, a);
    va_end(a);
    mc_log_text(line);
}
void mc_launcher_save(const char *, const char *, const char *, int, const char *, const char *, int) {}
void mc_launcher_save_address(const char *) {}
int mc_samp_config_get(const char *, const char *, int missing) { return missing; }
int mc_samp_config_set(const char *, const char *, int) { return 1; }
void mc_ui_receive(const char *, const char *) {}
}

@interface GameController : UIViewController
@end
@implementation GameController
- (UIInterfaceOrientationMask)supportedInterfaceOrientations
{
    return UIInterfaceOrientationMaskLandscape;
}
- (BOOL)prefersStatusBarHidden
{
    return YES;
}
@end

@interface PageDelegate : UIResponder <UIApplicationDelegate>
@end
@implementation PageDelegate
- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)options
{
    Window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    Window.rootViewController = [GameController new];
    root().backgroundColor = [UIColor colorWithRed:Game.r / 255. green:Game.g / 255. blue:Game.b / 255. alpha:1];
    [Window makeKeyAndVisible];
    Site = [[NSUserDefaults standardUserDefaults] stringForKey:@"site"].UTF8String ?: "";
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        say("%s iOS %s, %.0f x %.0f points, pages from %s", UIDevice.currentDevice.name.UTF8String, UIDevice.currentDevice.systemVersion.UTF8String,
            root().bounds.size.width, root().bounds.size.height, Site.c_str());
        mc_malaycity_start(MC_PLATFORM_IPHONE, 1);
        mc_ui_install((__bridge void *)Window);
        std::thread([] {
            rest(4);
            test();
        }).detach();
    });
    return YES;
}
@end

int main(int argc, char **argv)
{
    @autoreleasepool
    {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([PageDelegate class]));
    }
}
