#import <Cocoa/Cocoa.h>
#import <objc/runtime.h>
#import <objc/message.h>
#import <ApplicationServices/ApplicationServices.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <libproc.h>
#include <string.h>
#include <math.h>

extern int _CGSDefaultConnection(void);
extern CGError CGSSetConnectionProperty(int cid, int targetCid, CFStringRef key, CFTypeRef value);

@interface NoxPanel : NSPanel
@end

@implementation NoxPanel
- (BOOL)canBecomeKeyWindow { return NO; }
- (BOOL)canBecomeMainWindow { return NO; }
@end

void makeOverlay(void* nsWindow) {
    NSWindow* window = (__bridge NSWindow*)nsWindow;
    object_setClass(window, [NoxPanel class]);
    NSPanel* panel = (NSPanel*)window;
    panel.styleMask |= NSWindowStyleMaskNonactivatingPanel;
    SEL preventsActivation = NSSelectorFromString(@"_setPreventsActivation:");
    if ([panel respondsToSelector:preventsActivation])
        ((void (*)(id, SEL, BOOL))objc_msgSend)(panel, preventsActivation, YES);
    panel.becomesKeyOnlyIfNeeded = YES;
    panel.hidesOnDeactivate = NO;
    panel.acceptsMouseMovedEvents = YES;
    panel.hasShadow = NO;
    panel.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary | NSWindowCollectionBehaviorIgnoresCycle;
    int connection = _CGSDefaultConnection();
    CGSSetConnectionProperty(connection, connection, CFSTR("SetsCursorInBackground"), kCFBooleanTrue);
}

static bool owner(NSDictionary* info, const char* name) {
    char process[64] = {0};
    pid_t pid = [info[(__bridge NSString*)kCGWindowOwnerPID] intValue];
    return proc_name(pid, process, sizeof(process)) > 0 && strcmp(process, name) == 0;
}

bool rbxContentRect(double* out, uint32_t* id, double* covers, int* coverCount) {
    NSArray* windows = CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID));
    CGRect best = CGRectZero;
    uint32_t bestId = 0;
    NSUInteger bestIndex = 0;

    for (NSUInteger index = 0; index < windows.count; index++) {
        NSDictionary* info = windows[index];
        if (!owner(info, "RobloxPlayer"))
            continue;
        if ([info[(__bridge NSString*)kCGWindowLayer] intValue] != 0)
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

    int count = 0;
    uint32_t above = bestId;
    pid_t self = getpid();
    for (NSUInteger index = 0; index < bestIndex; index++) {
        NSDictionary* info = windows[index];
        if ([info[(__bridge NSString*)kCGWindowLayer] intValue] != 0)
            continue;
        if ([info[(__bridge NSString*)kCGWindowOwnerPID] intValue] == self)
            continue;

        CGRect rect = CGRectZero;
        if (!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)info[(__bridge NSString*)kCGWindowBounds], &rect))
            continue;
        if (owner(info, "backend")) {
            if (above == bestId && fabs(rect.origin.x - best.origin.x) < 2 &&
                fabs(rect.size.width - best.size.width) < 2 && CGRectIntersectsRect(rect, best)) {
                above = [info[(__bridge NSString*)kCGWindowNumber] unsignedIntValue];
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

    *(out + 0) = best.origin.x;
    *(out + 1) = best.origin.y + bar;
    *(out + 2) = best.size.width;
    *(out + 3) = best.size.height - bar;
    *id = above;
    *coverCount = count;
    return true;
}

void orderAbove(void* nsWindow, uint32_t id, bool occluded) {
    NSWindow* window = (__bridge NSWindow*)nsWindow;
    window.level = occluded ? NSNormalWindowLevel : NSFloatingWindowLevel;
    [window orderWindow:NSWindowAbove relativeTo:(NSInteger)id];
}

void orderOut(void* nsWindow) {
    [(__bridge NSWindow*)nsWindow orderOut:nil];
}

typedef bool (*HitTest)(double x, double y);
typedef void (*PointerEvent)(int kind, double x, double y, bool command);

static HitTest hitTest;
static PointerEvent pointerEvent;
static CFMachPortRef mouseTap;
static bool swallowing;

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

    if (type == kCGEventLeftMouseDown) {
        swallowing = hitTest(point.x, point.y);
        pointerEvent(1, point.x, point.y, command);
        return swallowing ? NULL : event;
    }

    if (type == kCGEventLeftMouseUp) {
        bool swallow = swallowing;
        swallowing = false;
        pointerEvent(2, point.x, point.y, command);
        return swallow ? NULL : event;
    }

    pointerEvent(0, point.x, point.y, command);
    return (type == kCGEventLeftMouseDragged && swallowing) ? NULL : event;
}

void startMouseTap(HitTest hit, PointerEvent pointer) {
    hitTest = hit;
    pointerEvent = pointer;

    NSDictionary* options = @{(__bridge id)kAXTrustedCheckOptionPrompt: @YES};
    AXIsProcessTrustedWithOptions((__bridge CFDictionaryRef)options);

    [NSThread detachNewThreadWithBlock:^{
        CGEventMask mask = CGEventMaskBit(kCGEventMouseMoved) | CGEventMaskBit(kCGEventLeftMouseDragged) | CGEventMaskBit(kCGEventLeftMouseDown) | CGEventMaskBit(kCGEventLeftMouseUp);
        mouseTap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap, kCGEventTapOptionDefault, mask, onMouse, NULL);
        if (!mouseTap)
            return;

        CFRunLoopSourceRef source = CFMachPortCreateRunLoopSource(NULL, mouseTap, 0);
        CFRunLoopAddSource(CFRunLoopGetCurrent(), source, kCFRunLoopCommonModes);
        CGEventTapEnable(mouseTap, true);
        CFRunLoopRun();
    }];
}

void setPointerCursor(int mode) {
    dispatch_async(dispatch_get_main_queue(), ^{
        NSCursor* cursor = [NSCursor arrowCursor];
        if (mode == 1)
            cursor = [NSCursor pointingHandCursor];
        else if (mode == 2) {
            cursor = [NSCursor resizeUpDownCursor];
            if (@available(macOS 15.0, *)) {
                cursor = [NSCursor frameResizeCursorFromPosition:NSCursorFrameResizePositionBottomRight inDirections:NSCursorFrameResizeDirectionsAll];
            } else {
                SEL diagonal = NSSelectorFromString(@"_windowResizeNorthWestSouthEastCursor");
                if ([NSCursor respondsToSelector:diagonal])
                    cursor = ((NSCursor* (*)(id, SEL))objc_msgSend)([NSCursor class], diagonal);
            }
        }
        [cursor set];
    });
}
