#import <Cocoa/Cocoa.h>
#include <math.h>
#include "dm.hpp"
#include <unordered_map>


extern "C" void updateFrames(uintptr_t base) {
    auto& frames = api::current()->frames;
    if (features::on(features::Name::Esp))
        frames.frames = esp::frames(base);
    else
        frames.frames.clear();

    if (!frames.frames.empty()) {
        frames.width = frames.frames[0].width;
        frames.height = frames.frames[0].height;
        return;
    }

    visual::State state{};
    if (config::current().fovcircle.enabled)
        visual::state(base, state);
    frames.width = state.width;
    frames.height = state.height;
}

extern "C" float frameWidth(void) {
    return api::current()->frames.width;
}

extern "C" float frameHeight(void) {
    return api::current()->frames.height;
}

// rn it only renders boxes, names, and health of players
// the current esp rendering gui is just for testing and it will not be in the full release upd
static void drawPlayer(const esp::Frame& frame, NSRect bounds) {
    CGFloat sx = bounds.size.width / frame.width;
    CGFloat sy = bounds.size.height / frame.height;
    NSRect box = NSMakeRect(frame.box.x * sx, frame.box.y * sy, frame.box.width * sx, frame.box.height * sy);
    NSBezierPath* outline = [NSBezierPath bezierPathWithRect:box];

    [[NSColor colorWithWhite:0 alpha:0.85] setStroke];
    outline.lineWidth = 3;
    [outline stroke];
    [[NSColor whiteColor] setStroke];
    outline.lineWidth = 1;
    [outline stroke];

    CGFloat health = fmin(fmax(frame.health / frame.maxHealth, 0), 1);
    NSColor* healthColor = [NSColor colorWithCalibratedHue:health * 0.33 saturation:0.9 brightness:1 alpha:1];
    NSRect bar = NSMakeRect(box.origin.x - 7, box.origin.y, 4, box.size.height);
    [[NSColor colorWithWhite:0 alpha:0.85] setFill];
    NSRectFill(NSInsetRect(bar, -1, -1));
    bar.origin.y += bar.size.height * (1 - health);
    bar.size.height *= health;
    [healthColor setFill];
    NSRectFill(bar);

    NSString* name = [NSString stringWithUTF8String:frame.name.c_str()];
    NSString* text = [NSString stringWithFormat:@"%@  %.0f HP", name, frame.health];
    NSDictionary* attrs = @{
        NSFontAttributeName: [NSFont systemFontOfSize:11 weight:NSFontWeightSemibold],
        NSForegroundColorAttributeName: [NSColor whiteColor]
    };
    NSSize size = [text sizeWithAttributes:attrs];
    NSPoint at = NSMakePoint(NSMidX(box) - size.width / 2, fmax(2, box.origin.y - size.height - 6));
    NSRect background = NSMakeRect(at.x - 5, at.y - 2, size.width + 10, size.height + 4);
    [[NSColor colorWithWhite:0 alpha:0.8] setFill];
    [[NSBezierPath bezierPathWithRoundedRect:background xRadius:3 yRadius:3] fill];
    [text drawAtPoint:at withAttributes:attrs];
}

extern "C" void drawFrames(NSRect bounds) {
    for (const auto& frame : api::current()->frames.frames)
        drawPlayer(frame, bounds);
}
