#import <Cocoa/Cocoa.h>
#include <math.h>
#include "overlay.h"

static DrawFrame frames[256];
static size_t count = 0;
static float width = 0;
static float height = 0;

void updateFrames(uintptr_t base) {
    count = readFrames(base, frames, 256);
    if (count) {
        width = frames[0].sw;
        height = frames[0].sh;
    }
}

float frameWidth(void) {
    return width;
}

float frameHeight(void) {
    return height;
}

// rn it only renders boxes, names, and health of players
// the current esp rendering gui is just for testing and it will not be in the full release upd
static void drawPlayer(const DrawFrame* frame, NSRect bounds) {
    CGFloat sx = bounds.size.width / frame->sw;
    CGFloat sy = bounds.size.height / frame->sh;
    NSRect box = NSMakeRect(frame->x * sx, frame->y * sy, frame->w * sx, frame->h * sy);
    NSBezierPath* outline = [NSBezierPath bezierPathWithRect:box];

    [[NSColor colorWithWhite:0 alpha:0.85] setStroke];
    outline.lineWidth = 3;
    [outline stroke];
    [[NSColor whiteColor] setStroke];
    outline.lineWidth = 1;
    [outline stroke];

    CGFloat health = fmin(fmax(frame->hp / frame->maxHp, 0), 1);
    NSColor* healthColor = [NSColor colorWithCalibratedHue:health * 0.33 saturation:0.9 brightness:1 alpha:1];
    NSRect bar = NSMakeRect(box.origin.x - 7, box.origin.y, 4, box.size.height);
    [[NSColor colorWithWhite:0 alpha:0.85] setFill];
    NSRectFill(NSInsetRect(bar, -1, -1));
    bar.origin.y += bar.size.height * (1 - health);
    bar.size.height *= health;
    [healthColor setFill];
    NSRectFill(bar);

    NSString* name = [NSString stringWithUTF8String:frame->name];
    NSString* text = [NSString stringWithFormat:@"%@  %.0f HP", name, frame->hp];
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

void drawFrames(NSRect bounds) {
    for (size_t i = 0; i < count; i++)
        drawPlayer(&frames[i], bounds);
}
