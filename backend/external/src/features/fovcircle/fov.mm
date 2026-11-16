#import <Cocoa/Cocoa.h>
#include "dm.hpp"

extern "C" float frameWidth(void);
extern "C" float frameHeight(void);

extern "C" void drawFov(NSRect bounds) {
    if (!config::current().fovcircle.enabled)
        return;

    float width = frameWidth();
    float height = frameHeight();
    if (width <= 0 || height <= 0)
        return;

    CGFloat x = config::current().fovcircle.radius * bounds.size.width / width;
    CGFloat y = config::current().fovcircle.radius * bounds.size.height / height;
    NSRect circle = NSMakeRect(NSMidX(bounds) - x, NSMidY(bounds) - y, x * 2, y * 2);
    NSBezierPath* line = [NSBezierPath bezierPathWithOvalInRect:circle];

    [[NSColor colorWithWhite:1 alpha:0.15] setFill];
    [line fill];
    [[NSColor colorWithWhite:0 alpha:0.8] setStroke];
    line.lineWidth = config::current().fovcircle.thickness + 2;
    [line stroke];
    [[NSColor whiteColor] setStroke];
    line.lineWidth = config::current().fovcircle.thickness;
    [line stroke];
}
