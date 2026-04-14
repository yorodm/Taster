
#include <TargetConditionals.h>
#if TARGET_OS_IOS == 1 || TARGET_OS_VISION == 1
#import <UIKit/UIKit.h>
#else
#import <Cocoa/Cocoa.h>
#endif

#define IPLUG_AUVIEWCONTROLLER IPlugAUViewController_vTaster
#define IPLUG_AUAUDIOUNIT IPlugAUAudioUnit_vTaster
#import <TasterAU/IPlugAUViewController.h>
#import <TasterAU/IPlugAUAudioUnit.h>

//! Project version number for TasterAU.
FOUNDATION_EXPORT double TasterAUVersionNumber;

//! Project version string for TasterAU.
FOUNDATION_EXPORT const unsigned char TasterAUVersionString[];

@class IPlugAUViewController_vTaster;
