#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#include <stdint.h>
#include <sys/types.h>

// skidded from the old nox src ofc (but modified)

void updateFrames(uintptr_t base);
float frameWidth(void);
float frameHeight(void);
void drawFrames(NSRect bounds);
void drawFov(NSRect bounds, NSPoint mouse);
bool showOverlay(void);
bool useRbx(void* rbx);
pid_t rbxPid(void);
uintptr_t rbxBase(void);

bool rbxWindow(pid_t pid, NSRect* out, CGWindowID* id) {
    NSArray* windows = CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID));
    CGRect best = CGRectZero;
    CGWindowID bestId = kCGNullWindowID;

    for (NSDictionary* info in windows) {
        if ([info[(__bridge NSString*)kCGWindowOwnerPID] intValue] != pid)
            continue;
        if ([info[(__bridge NSString*)kCGWindowLayer] intValue] != 0)
            continue;

        CGRect rect = CGRectZero;
        if (!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)info[(__bridge NSString*)kCGWindowBounds], &rect)) {
            continue;
        }
        if (rect.size.width * rect.size.height > best.size.width * best.size.height)
        {
            best = rect;
            bestId = [info[(__bridge NSString*)kCGWindowNumber] unsignedIntValue];
        }
    }

    if (best.size.width < 100 || best.size.height < 100)
        return false;

    NSScreen* primary = [NSScreen screens].firstObject;
    if (!primary)
        return false;

    *out = NSMakeRect(best.origin.x, NSMaxY(primary.frame) - CGRectGetMaxY(best), best.size.width, best.size.height);
    if (id)
        *id = bestId;
    return true;
}

@interface Panel : NSPanel
@end

@implementation Panel
- (BOOL)canBecomeKeyWindow { return NO; }
- (BOOL)canBecomeMainWindow { return NO; }
@end

@interface View : NSView
@property void* rbx;
@end

static void drawFeatures(View* view) {
    drawFrames(view.bounds);
    NSPoint mouse = [view.window convertPointFromScreen:[NSEvent mouseLocation]];
    drawFov(view.bounds, [view convertPoint:mouse fromView:nil]);
}

@implementation View

- (BOOL)isOpaque { return NO; }
- (BOOL)isFlipped { return YES; }

- (void)drawRect:(NSRect)dirtyRect {
    if (!useRbx(self.rbx))
        return;
    [[NSColor clearColor] setFill];
    NSRectFillUsingOperation(self.bounds, NSCompositingOperationCopy);
    drawFeatures(self);
}

@end

int start(void* rbx) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];

        __block NSRect bounds = NSMakeRect(0, 0, 100, 100);
        __block CGWindowID rbxId = kCGNullWindowID;
        useRbx(rbx);
        rbxWindow(rbxPid(), &bounds, &rbxId);

        Panel* panel = [[Panel alloc] initWithContentRect:bounds styleMask:NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
        panel.opaque = NO;
        panel.backgroundColor = [NSColor clearColor];
        panel.hasShadow = NO;
        panel.ignoresMouseEvents = YES;
        panel.hidesOnDeactivate = NO;
        panel.level = NSNormalWindowLevel;
        panel.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary | NSWindowCollectionBehaviorIgnoresCycle;

        View* view = [[View alloc] initWithFrame:panel.contentView.bounds];
        view.rbx = rbx;
        view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        panel.contentView = view;

        NSTimer* timer = [NSTimer timerWithTimeInterval:1.0 / 60 repeats:YES block:^(NSTimer* timer) {
            if (!useRbx(rbx) || !showOverlay()) {
                [panel orderOut:nil];
                return;
            }

            if (!rbxWindow(rbxPid(), &bounds, &rbxId)) {
                rbxId = kCGNullWindowID;
                [panel orderOut:nil];
                return;
            }
            updateFrames(rbxBase());

            NSRect content = bounds;
            if (frameWidth() > 0)
                content.size.height = frameHeight() * bounds.size.width / frameWidth();
            [panel setFrame:content display:NO];
            BOOL focused = [NSWorkspace sharedWorkspace].frontmostApplication.processIdentifier == rbxPid();
            NSInteger level = focused ? NSNormalWindowLevel + 1 : NSNormalWindowLevel;
            if (panel.level != level)
                panel.level = level;
            [panel orderWindow:NSWindowAbove relativeTo:focused ? 0 : (NSInteger)rbxId];
            [view setNeedsDisplay:YES];
        }];

        [[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
        if (rbxId != kCGNullWindowID)
            [panel orderWindow:NSWindowAbove relativeTo:(NSInteger)rbxId];
    }

    return 0;
}
