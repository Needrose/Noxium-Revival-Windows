#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#include <stdio.h>
#include <stdint.h>
#include <sys/types.h>
#include "../features/esp/overlay/overlay.h"

// skidded from the old nox src ofc

void updateFrames(uintptr_t base);
float frameWidth(void);
float frameHeight(void);
void drawFrames(NSRect bounds);

static bool rbxWindow(pid_t pid, NSRect* out) {
    NSArray* windows = CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID));
    CGRect best = CGRectZero;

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
            best = rect;
    }

    if (best.size.width < 100 || best.size.height < 100)
        return false;

    NSScreen* primary = [NSScreen screens].firstObject;
    if (!primary)
        return false;

    *out = NSMakeRect(best.origin.x, NSMaxY(primary.frame) - CGRectGetMaxY(best), best.size.width, best.size.height);
    return true;
}

@interface Panel : NSPanel
@end

@implementation Panel
- (BOOL)canBecomeKeyWindow { return NO; }
- (BOOL)canBecomeMainWindow { return NO; }
@end

@interface View : NSView
@end

@implementation View

- (BOOL)isOpaque { return NO; }
- (BOOL)isFlipped { return YES; }

- (void)drawRect:(NSRect)dirtyRect {
    [[NSColor clearColor] setFill];
    NSRectFillUsingOperation(self.bounds, NSCompositingOperationCopy);
    drawFrames(self.bounds);
}

@end

int start(uintptr_t base, pid_t pid) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];

        __block NSRect bounds = NSMakeRect(0, 0, 100, 100);
        rbxWindow(pid, &bounds);

        Panel* panel = [[Panel alloc] initWithContentRect:bounds styleMask:NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
        panel.opaque = NO;
        panel.backgroundColor = [NSColor clearColor];
        panel.hasShadow = NO;
        panel.ignoresMouseEvents = YES;
        panel.hidesOnDeactivate = NO;
        panel.level = NSNormalWindowLevel + 1;
        panel.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary | NSWindowCollectionBehaviorIgnoresCycle;

        View* view = [[View alloc] initWithFrame:panel.contentView.bounds];
        view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        panel.contentView = view;

        NSTimer* timer = [NSTimer timerWithTimeInterval:1.0 / 60 repeats:YES block:^(NSTimer* timer) {
            rbxWindow(pid, &bounds);
            updateFrames(base);

            NSRect content = bounds;
            if (frameWidth() > 0)
                content.size.height = frameHeight() * bounds.size.width / frameWidth();
            [panel setFrame:content display:NO];
            [view setNeedsDisplay:YES];
        }];

        [[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
        [panel orderFrontRegardless];
        fflush(stdout);
        [NSApp run];
        [timer invalidate];
        [panel close];
    }

    return 0;
}
