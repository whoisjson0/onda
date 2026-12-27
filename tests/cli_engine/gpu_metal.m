// Stand-in for engine/gpu_metal.m, for tests/cli.sh: it shows that the Objective-C part and Apple's
// frameworks are built in, and leaves the graphics chip alone.
#import <Foundation/Foundation.h>

const char *gpu_name(void) { return [NSString stringWithFormat:@"stand-%@", @"in"].UTF8String; }
