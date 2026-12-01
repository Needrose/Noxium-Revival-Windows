// yes this file was partly vibecoded because i have NO idea how to use objc, ty to falrux for fixing a lot of things in this tho
#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
#import <objc/runtime.h>
#import <objc/message.h>
#import <ApplicationServices/ApplicationServices.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <libproc.h>
#include <string.h>
#include <math.h>

typedef int (*DefaultConnectionFn)(void);
typedef CGError (*SetConnectionPropertyFn)(int, int, CFStringRef, CFTypeRef);

static BOOL textInputActive;
static uint32_t lastAboveId;

@interface NoxPanel : NSPanel
@end

@implementation NoxPanel
- (BOOL)canBecomeKeyWindow { return textInputActive; }
- (BOOL)canBecomeMainWindow { return NO; }
@end

void makeOverlay(void* nsWindow) {
    NSWindow* window = (__bridge NSWindow*)nsWindow;
    if (![window isKindOfClass:[NSWindow class]])
        return;

    object_setClass(window, [NoxPanel class]);
    if (![window isKindOfClass:[NSPanel class]])
        return;

    NSPanel* panel = (NSPanel*)window;
    panel.styleMask |= NSWindowStyleMaskNonactivatingPanel;
    SEL preventsActivation = NSSelectorFromString(@"_setPreventsActivation:");
    if ([panel respondsToSelector:preventsActivation])
        ((void (*)(id, SEL, BOOL))objc_msgSend)(panel, preventsActivation, YES);
    panel.becomesKeyOnlyIfNeeded = YES;
    panel.hidesOnDeactivate = NO;
    panel.acceptsMouseMovedEvents = YES;
    panel.hasShadow = NO;
    panel.animationBehavior = NSWindowAnimationBehaviorNone;
    panel.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary | NSWindowCollectionBehaviorIgnoresCycle;

    DefaultConnectionFn defaultConnection = (DefaultConnectionFn)dlsym(RTLD_DEFAULT, "_CGSDefaultConnection");
    SetConnectionPropertyFn setProperty = (SetConnectionPropertyFn)dlsym(RTLD_DEFAULT, "CGSSetConnectionProperty");
    if (defaultConnection && setProperty) {
        int connection = defaultConnection();
        setProperty(connection, connection, CFSTR("SetsCursorInBackground"), kCFBooleanTrue);
    }
}

static NSView* findWebView(NSView* view) {
    if ([view isKindOfClass:[WKWebView class]])
        return view;
    for (NSView* subview in view.subviews) {
        NSView* found = findWebView(subview);
        if (found)
            return found;
    }
    return nil;
}

void setTextInput(void* nsWindow, bool active) {
    NSWindow* window = (__bridge NSWindow*)nsWindow;
    textInputActive = active;

    if (active) {
        [window makeKeyWindow];
        NSView* webView = findWebView(window.contentView);
        if (webView)
            [window makeFirstResponder:webView];
        return;
    }

    if (!window.isKeyWindow)
        return;
    [window orderOut:nil];
    if (lastAboveId)
        [window orderWindow:NSWindowAbove relativeTo:(NSInteger)lastAboveId];
}

static NSMutableDictionary<NSNumber*, NSString*>* processNames;
static CFAbsoluteTime processNamesCleared;
static pid_t lastRobloxPid;

static NSString* processName(pid_t pid) {
    CFAbsoluteTime now = CFAbsoluteTimeGetCurrent();
    if (!processNames || now - processNamesCleared > 5.0) {
        processNames = [NSMutableDictionary dictionary];
        processNamesCleared = now;
    }
    NSString* cached = processNames[@(pid)];
    if (cached)
        return cached;

    char name[64] = {0};
    if (proc_name(pid, name, sizeof(name)) <= 0)
        return @"";
    NSString* result = [NSString stringWithUTF8String:name] ?: @"";
    processNames[@(pid)] = result;
    return result;
}

static bool owner(NSDictionary* info, NSString* name) {
    pid_t pid = [info[(__bridge NSString*)kCGWindowOwnerPID] intValue];
    return [processName(pid) isEqualToString:name];
}

bool rbxContentRect(double* out, uint32_t* id, double* covers, int* coverCount, bool* needsOrder) {
    NSArray* windows = CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID));
    CGRect best = CGRectZero;
    uint32_t bestId = 0;
    NSUInteger bestIndex = 0;
    NSUInteger ownIndex = NSNotFound;
    pid_t self = getpid();
    pid_t frontmost = NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier;
    pid_t target = frontmost == self ? lastRobloxPid : frontmost;

    if (target <= 0 || ![processName(target) isEqualToString:@"RobloxPlayer"])
        return false;

    for (NSUInteger index = 0; index < windows.count; index++) {
        NSDictionary* info = windows[index];
        pid_t pid = [info[(__bridge NSString*)kCGWindowOwnerPID] intValue];

        if (pid == self) {
            if (ownIndex == NSNotFound)
                ownIndex = index;
            continue;
        }
        if ([info[(__bridge NSString*)kCGWindowLayer] intValue] != 0)
            continue;
        if (pid != target)
            continue;

        CGRect rect = CGRectZero;
        if (!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)info[(__bridge NSString*)kCGWindowBounds], &rect))
            continue;
        if (rect.size.width * rect.size.height > best.size.width * best.size.height) {
            best = rect;
            bestId = [info[(__bridge NSString*)kCGWindowNumber] unsignedIntValue];
            bestIndex = index;
        }
    }

    if (best.size.width < 100 || best.size.height < 100)
        return false;

    lastRobloxPid = target;

    int count = 0;
    uint32_t above = bestId;
    NSUInteger aboveIndex = bestIndex;
    for (NSUInteger index = 0; index < bestIndex; index++) {
        NSDictionary* info = windows[index];
        if ([info[(__bridge NSString*)kCGWindowLayer] intValue] != 0)
            continue;
        if ([info[(__bridge NSString*)kCGWindowOwnerPID] intValue] == self)
            continue;

        CGRect rect = CGRectZero;
        if (!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)info[(__bridge NSString*)kCGWindowBounds], &rect))
            continue;
        if (!CGRectIntersectsRect(rect, best))
            continue;
        if (owner(info, @"backend")) {
            if (above == bestId && fabs(rect.origin.x - best.origin.x) < 2 && fabs(rect.size.width - best.size.width) < 2) {
                above = [info[(__bridge NSString*)kCGWindowNumber] unsignedIntValue];
                aboveIndex = index;
            }
            continue;
        }
        CGRect overlap = CGRectIntersection(rect, best);
        if (count < 8 && overlap.size.width * overlap.size.height > 64) {
            covers[count * 4] = rect.origin.x;
            covers[count * 4 + 1] = rect.origin.y;
            covers[count * 4 + 2] = rect.size.width;
            covers[count * 4 + 3] = rect.size.height;
            count++;
        }
    }

    NSScreen* primary = [NSScreen screens].firstObject;
    CGFloat bar = [NSWindow frameRectForContentRect:NSMakeRect(0, 0, 100, 100) styleMask:NSWindowStyleMaskTitled].size.height - 100;
    if (primary && best.size.height >= primary.frame.size.height)
        bar = 0;

    out[0] = best.origin.x;
    out[1] = best.origin.y + bar;
    out[2] = best.size.width;
    out[3] = best.size.height - bar;
    *id = above;
    *coverCount = count;
    *needsOrder = (ownIndex == NSNotFound || ownIndex > aboveIndex);
    lastAboveId = above;
    return true;
}

void orderAbove(void* nsWindow, uint32_t id, bool occluded) {
    NSWindow* window = (__bridge NSWindow*)nsWindow;
    NSWindowLevel level = occluded ? NSNormalWindowLevel : NSFloatingWindowLevel;
    if (window.level != level)
        window.level = level;
    [window orderWindow:NSWindowAbove relativeTo:(NSInteger)id];
}

void orderOut(void* nsWindow) {
    [(__bridge NSWindow*)nsWindow orderOut:nil];
}

typedef bool (*HitTest)(double x, double y);
typedef void (*PointerEvent)(int kind, double x, double y, bool command, double deltaX, double deltaY);
typedef void (*TapFailed)(void);

static HitTest hitTest;
static PointerEvent pointerEvent;
static CFMachPortRef mouseTap;
static bool swallowing;
static bool swallowingRight;

static CGEventRef onMouse(CGEventTapProxy proxy, CGEventType type, CGEventRef event, void* info) {
    (void)proxy;
    (void)info;

    if (type == kCGEventTapDisabledByTimeout || type == kCGEventTapDisabledByUserInput) {
        if (mouseTap)
            CGEventTapEnable(mouseTap, true);
        return event;
    }

    CGPoint point = CGEventGetLocation(event);
    bool command = (CGEventGetFlags(event) & kCGEventFlagMaskCommand) != 0;

    if (type == kCGEventFlagsChanged) {
        int64_t keyCode = CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode);
        if (keyCode == 58 && (CGEventGetFlags(event) & kCGEventFlagMaskAlternate))
            pointerEvent(5, point.x, point.y, command, 0, 0);
        return event;
    }

    if (type == kCGEventScrollWheel) {
        if (!hitTest(point.x, point.y))
            return event;
        double deltaX = -CGEventGetDoubleValueField(event, kCGScrollWheelEventPointDeltaAxis2);
        double deltaY = -CGEventGetDoubleValueField(event, kCGScrollWheelEventPointDeltaAxis1);
        pointerEvent(6, point.x, point.y, command, deltaX, deltaY);
        return NULL;
    }

    if (type == kCGEventLeftMouseDown) {
        swallowing = hitTest(point.x, point.y);
        pointerEvent(1, point.x, point.y, command, 0, 0);
        return swallowing ? NULL : event;
    }

    if (type == kCGEventLeftMouseUp) {
        bool swallow = swallowing;
        swallowing = false;
        pointerEvent(2, point.x, point.y, command, 0, 0);
        return swallow ? NULL : event;
    }

    if (type == kCGEventRightMouseDown) {
        swallowingRight = hitTest(point.x, point.y);
        pointerEvent(3, point.x, point.y, command, 0, 0);
        return swallowingRight ? NULL : event;
    }

    if (type == kCGEventRightMouseUp) {
        bool swallow = swallowingRight;
        swallowingRight = false;
        pointerEvent(4, point.x, point.y, command, 0, 0);
        return swallow ? NULL : event;
    }

    pointerEvent(0, point.x, point.y, command, 0, 0);
    return (type == kCGEventLeftMouseDragged && swallowing) ? NULL : event;
}

void startMouseTap(HitTest hit, PointerEvent pointer, TapFailed failed) {
    hitTest = hit;
    pointerEvent = pointer;

    [NSThread detachNewThreadWithBlock:^{
        CGEventMask mask = CGEventMaskBit(kCGEventMouseMoved) | CGEventMaskBit(kCGEventLeftMouseDragged) | CGEventMaskBit(kCGEventLeftMouseDown) | CGEventMaskBit(kCGEventLeftMouseUp) | CGEventMaskBit(kCGEventRightMouseDown) | CGEventMaskBit(kCGEventRightMouseUp) | CGEventMaskBit(kCGEventScrollWheel) | CGEventMaskBit(kCGEventFlagsChanged);
        mouseTap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap, kCGEventTapOptionDefault, mask, onMouse, NULL);
        if (!mouseTap) {
            NSLog(@"Noxium: could not create the mouse event tap. Grant Accessibility permission and restart.");
            if (failed)
                failed();
            return;
        }

        CFRunLoopSourceRef source = CFMachPortCreateRunLoopSource(NULL, mouseTap, 0);
        CFRunLoopAddSource(CFRunLoopGetCurrent(), source, kCFRunLoopCommonModes);
        CGEventTapEnable(mouseTap, true);
        CFRunLoopRun();
    }];
}

int requestPermissions(void) {
    @autoreleasepool {
        NSDictionary* options = @{(__bridge id)kAXTrustedCheckOptionPrompt: @YES};
        bool accessibility = AXIsProcessTrustedWithOptions((__bridge CFDictionaryRef)options);
        bool listen = false;
        bool post = false;
        if (@available(macOS 10.15, *)) {
            listen = CGRequestListenEventAccess();
            post = CGRequestPostEventAccess();
        }

        return (accessibility ? 1 : 0) | (listen ? 2 : 0) | (post ? 4 : 0);
    }
}

void setPointerCursor(int mode) {
    dispatch_async(dispatch_get_main_queue(), ^{
        NSCursor* cursor = [NSCursor arrowCursor];
        if (mode == 1)
            cursor = [NSCursor pointingHandCursor];
        else if (mode == 3)
            cursor = [NSCursor operationNotAllowedCursor];
        else if (mode == 2) {
            cursor = [NSCursor resizeUpDownCursor];
            SEL frameResize = NSSelectorFromString(@"frameResizeCursorFromPosition:inDirections:");
            if ([NSCursor respondsToSelector:frameResize]) {
                cursor = ((NSCursor* (*)(id, SEL, NSUInteger, NSUInteger))objc_msgSend)(
                    [NSCursor class], frameResize, (NSUInteger)12, (NSUInteger)3
                );
            } else {
                SEL diagonal = NSSelectorFromString(@"_windowResizeNorthWestSouthEastCursor");
                if ([NSCursor respondsToSelector:diagonal])
                    cursor = ((NSCursor* (*)(id, SEL))objc_msgSend)([NSCursor class], diagonal);
            }
        }
        [cursor set];
    });
}
