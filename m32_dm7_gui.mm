#import <Cocoa/Cocoa.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include "m32_dm7_core.hpp"

@interface DropZoneView : NSView
@property (assign) id delegateTarget;
@end

@implementation DropZoneView
- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self) { [self registerForDraggedTypes:@[NSPasteboardTypeFileURL]]; }
    return self;
}
- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)sender { return NSDragOperationCopy; }
- (BOOL)performDragOperation:(id<NSDraggingInfo>)sender {
    NSPasteboard *pb = [sender draggingPasteboard];
    NSArray<NSURL *> *urls = [pb readObjectsForClasses:@[[NSURL class]] options:@{NSPasteboardURLReadingFileURLsOnlyKey: @YES}];
    if (urls.count > 0 && [self.delegateTarget respondsToSelector:@selector(handleDroppedURLs:)]) {
        [self.delegateTarget performSelector:@selector(handleDroppedURLs:) withObject:urls];
        return YES;
    }
    return NO;
}
@end

@interface AppDelegate : NSObject <NSApplicationDelegate>
@property (strong) NSWindow *window;
@property (strong) NSTextField *headerLabel;
@property (strong) NSTextField *tplLabel;
@property (strong) NSTextField *inputPathField;
@property (strong) NSTextField *templatePathField;
@property (strong) NSTextField *outputPathField;
@property (strong) NSTextField *directionLabel;
@property (strong) NSTextField *statusLabel;
@property (strong) NSButton *browseInputBtn;
@property (strong) NSButton *browseTplBtn;
@property (strong) NSButton *browseOutputBtn;
@property (strong) NSButton *danteCheckBox;
@property (strong) NSButton *mergeScenesCheckBox;
@property (strong) NSButton *convertButton;
@property (strong) NSButton *aboutButton;
@property (strong) NSButton *quitButton;
@property (strong) NSSegmentedControl *langSwitch;
@property (strong) NSTextView *previewTextView;
@property (strong) NSArray<NSURL *> *batchURLs;
@property (assign) BOOL isEnglish;
@end

@implementation AppDelegate

- (void)showAboutPanel:(id)sender {
    NSAlert *alert = [[NSAlert alloc] init];
    if (self.isEnglish) {
        alert.messageText = @"M32 DM7 Converter — Version 12.0.0 Stage Edition Edition";
        alert.informativeText = @"Bidirectional Midas M32-Edit <-> Yamaha DM7 Editor Converter\n\n"
                                @"Developed by: LGProd-Audio\n"
                                @"Date: December 2026\n"
                                @"GitHub: https://github.com"
                                @"License: GNU General Public License v3 (GNU GPLv3)";
        [alert addButtonWithTitle:@"Close"];
        [alert addButtonWithTitle:@"Open GitHub"];
    } else {
        alert.messageText = @"M32 DM7 Converter — Version 12.0.0 Stage Edition Edition";
        alert.informativeText = @"Convertisseur bidirectionnel Midas M32-Edit <-> Yamaha DM7 Editor\n\n"
                                @"Développé par : LGProd-Audio\n"
                                @"Date : Décembre 2026\n"
                                @"GitHub : https://github.comLGProd-Audio\n\n"
                                @"Licence : GNU General Public License v3 (GNU GPLv3)";
        [alert addButtonWithTitle:@"Fermer"];
        [alert addButtonWithTitle:@"Ouvrir GitHub"];
    }
    if ([alert runModal] == NSAlertSecondButtonReturn) {
        [[NSWorkspace sharedWorkspace] openURL:[NSURL URLWithString:@"https://github.comLGProd-Audio"]];
    }
}

- (void)setupMainMenu {
    NSMenu *mainMenu = [[NSMenu alloc] init];
    NSMenuItem *appMenuItem = [[NSMenuItem alloc] init];
    [mainMenu addItem:appMenuItem];
    [NSApp setMainMenu:mainMenu];
    NSMenu *appMenu = [[NSMenu alloc] init];
    [appMenu addItem:[[NSMenuItem alloc] initWithTitle:@"À propos / About M32 DM7 Converter" action:@selector(showAboutPanel:) keyEquivalent:@""]];
    [appMenu addItem:[NSMenuItem separatorItem]];
    [appMenu addItem:[[NSMenuItem alloc] initWithTitle:@"Quitter / Quit" action:@selector(terminate:) keyEquivalent:@"q"]];
    [appMenuItem setSubmenu:appMenu];
}

- (void)toggleLanguage:(id)sender {
    self.isEnglish = (self.langSwitch.selectedSegment == 1);
    if (self.batchURLs.count > 0) {
        [self handleDroppedURLs:self.batchURLs];
    } else {
        self.directionLabel.stringValue = self.isEnglish ? @"Mode: Waiting for source file or folder" : @"Mode : En attente d'un fichier ou dossier source";
        self.previewTextView.string = self.isEnglish ? @"Channel preview (drag & drop a .scn, .shw, or .dm7f file to inspect)..." : @"Aperçu des tranches (glissez un fichier .scn, .shw ou .dm7f pour inspecter les voies)...";
    }
    if (self.isEnglish) {
        [self.window setTitle:@"Midas M32-Edit <-> Yamaha DM7 Editor Converter (v12.0.0 Stage Edition — GNU GPLv3)"];
        self.headerLabel.stringValue = @"1. Input File(s) or Folder (.scn / .shw / .dm7f) — Drag & Drop or Open:";
        self.tplLabel.stringValue = @"2. Yamaha DM7 Template File (embedded base.dm7f by default):";
        self.browseInputBtn.title = @"Open...";
        self.browseTplBtn.title = @"Template...";
        self.browseOutputBtn.title = @"Save As...";
        self.danteCheckBox.title = @"Remap Inputs 1..32 to Dante 1..32 (otherwise keep template patch)";
        self.mergeScenesCheckBox.title = @"Assemble multiple .scn files into a single multi-scene DM7 Show (Scenes 001..030)";
        self.convertButton.title = @"Convert + Patch HTML/CSV";
        self.aboutButton.title = @"About";
        self.quitButton.title = @"Quit";
    } else {
        [self.window setTitle:@"Convertisseur Midas M32-Edit <-> Yamaha DM7 Editor (v12.0.0 Stage Edition — Licence GNU GPLv3)"];
        self.headerLabel.stringValue = @"1. Fichier(s) ou dossier (.scn / .shw / .dm7f) — Glissez-déposez ici ou cliquez sur Ouvrir :";
        self.tplLabel.stringValue = @"2. Fichier modèle Yamaha DM7 (base.dm7f embarqué par défaut) :";
        self.browseInputBtn.title = @"Ouvrir...";
        self.browseTplBtn.title = @"Modèle...";
        self.browseOutputBtn.title = @"Enregistrer sous...";
        self.danteCheckBox.title = @"Remapper les entrées 1..32 vers Dante 1..32 (sinon conserver le patch du modèle)";
        self.mergeScenesCheckBox.title = @"Assembler plusieurs fichiers .scn en un seul Show DM7 multi-scènes (Scènes 001..030)";
        self.convertButton.title = @"Convertir + Patch HTML/CSV";
        self.aboutButton.title = @"À propos";
        self.quitButton.title = @"Quitter";
    }
}

- (void)applicationDidFinishLaunching:(NSNotification *)notification {
    [self setupMainMenu];
    self.isEnglish = NO;

    NSRect frame = NSMakeRect(0, 0, 680, 500);
    self.window = [[NSWindow alloc] initWithContentRect:frame
                                              styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable)
                                                backing:NSBackingStoreBuffered
                                                  defer:NO];
    [self.window center];

    DropZoneView *dv = [[DropZoneView alloc] initWithFrame:frame];
    dv.delegateTarget = self;
    [self.window setContentView:dv];

    self.langSwitch = [NSSegmentedControl segmentedControlWithLabels:@[@"FR", @"EN"] trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(toggleLanguage:)];
    self.langSwitch.frame = NSMakeRect(590, 462, 70, 24);
    self.langSwitch.selectedSegment = 0;
    [dv addSubview:self.langSwitch];

    self.headerLabel = [NSTextField labelWithString:@""];
    self.headerLabel.frame = NSMakeRect(20, 463, 560, 20);
    self.headerLabel.font = [NSFont boldSystemFontOfSize:13];
    [dv addSubview:self.headerLabel];

    self.inputPathField = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 430, 520, 24)];
    self.inputPathField.editable = NO;
    [dv addSubview:self.inputPathField];

    self.browseInputBtn = [NSButton buttonWithTitle:@"Ouvrir..." target:self action:@selector(selectInputFile:)];
    self.browseInputBtn.frame = NSMakeRect(550, 427, 110, 30);
    [dv addSubview:self.browseInputBtn];

    self.tplLabel = [NSTextField labelWithString:@""];
    self.tplLabel.frame = NSMakeRect(20, 396, 640, 20);
    [dv addSubview:self.tplLabel];

    self.templatePathField = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 364, 520, 24)];
    NSString *bundledBase = [[NSBundle mainBundle] pathForResource:@"base" ofType:@"dm7f"];
    NSString *desktopBase = [NSHomeDirectory() stringByAppendingPathComponent:@"Desktop/base.dm7f"];
    if ([[NSFileManager defaultManager] fileExistsAtPath:desktopBase]) self.templatePathField.stringValue = desktopBase;
    else if (bundledBase) self.templatePathField.stringValue = bundledBase;
    [dv addSubview:self.templatePathField];

    self.browseTplBtn = [NSButton buttonWithTitle:@"Modèle..." target:self action:@selector(selectTemplateFile:)];
    self.browseTplBtn.frame = NSMakeRect(550, 361, 110, 30);
    [dv addSubview:self.browseTplBtn];

    self.danteCheckBox = [NSButton checkboxWithTitle:@"" target:nil action:nil];
    self.danteCheckBox.frame = NSMakeRect(20, 332, 640, 20);
    [dv addSubview:self.danteCheckBox];

    self.mergeScenesCheckBox = [NSButton checkboxWithTitle:@"" target:nil action:nil];
    self.mergeScenesCheckBox.frame = NSMakeRect(20, 308, 640, 20);
    [dv addSubview:self.mergeScenesCheckBox];

    self.directionLabel = [NSTextField labelWithString:(self.isEnglish ? @"Mode: Waiting for source file or folder" : @"Mode : En attente d'un fichier ou dossier source")];
    self.directionLabel.frame = NSMakeRect(20, 278, 640, 20);
    self.directionLabel.textColor = [NSColor secondaryLabelColor];
    [dv addSubview:self.directionLabel];

    self.outputPathField = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 244, 520, 24)];
    [dv addSubview:self.outputPathField];

    self.browseOutputBtn = [NSButton buttonWithTitle:@"Enregistrer sous..." target:self action:@selector(selectOutputFile:)];
    self.browseOutputBtn.frame = NSMakeRect(550, 241, 110, 30);
    [dv addSubview:self.browseOutputBtn];

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect(20, 96, 640, 136)];
    scrollView.hasVerticalScroller = YES;
    scrollView.borderType = NSBezelBorder;
    self.previewTextView = [[NSTextView alloc] initWithFrame:NSMakeRect(0, 0, 620, 136)];
    self.previewTextView.editable = NO;
    self.previewTextView.font = [NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular];
    self.previewTextView.string = (self.isEnglish ? @"Channel preview (drag & drop a .scn, .shw, or .dm7f file to inspect)..." : @"Aperçu des tranches (glissez un fichier .scn, .shw ou .dm7f pour inspecter les voies)...");
    scrollView.documentView = self.previewTextView;
    [dv addSubview:scrollView];

    self.convertButton = [NSButton buttonWithTitle:@"Convertir + Patch HTML/CSV" target:self action:@selector(runConversion:)];
    self.convertButton.frame = NSMakeRect(20, 44, 220, 36);
    self.convertButton.bezelStyle = NSBezelStyleRounded;
    self.convertButton.keyEquivalent = @"\r";
    self.convertButton.enabled = NO;
    [dv addSubview:self.convertButton];

    self.aboutButton = [NSButton buttonWithTitle:@"À propos" target:self action:@selector(showAboutPanel:)];
    self.aboutButton.frame = NSMakeRect(440, 44, 105, 36);
    self.aboutButton.bezelStyle = NSBezelStyleRounded;
    [dv addSubview:self.aboutButton];

    self.quitButton = [NSButton buttonWithTitle:@"Quitter" target:NSApp action:@selector(terminate:)];
    self.quitButton.frame = NSMakeRect(555, 44, 105, 36);
    self.quitButton.bezelStyle = NSBezelStyleRounded;
    [dv addSubview:self.quitButton];

    self.statusLabel = [NSTextField labelWithString:@""];
    self.statusLabel.frame = NSMakeRect(20, 14, 640, 22);
    self.statusLabel.alignment = NSTextAlignmentCenter;
    [dv addSubview:self.statusLabel];

    [self toggleLanguage:nil];
    [self.window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
}

- (void)updatePreviewForURL:(NSURL *)url {
    if (!url) return;
    NSString *ext = url.pathExtension.lowercaseString;
    if ([ext isEqualToString:@"shw"]) {
        auto shwScenes = parseM32ShowFile([url.path UTF8String]);
        std::ostringstream oss;
        oss << "Show Midas/Behringer (.shw) : " << shwScenes.size() << (self.isEnglish ? " scene(s) detected, ready to inject into DM7!\n" : " scène(s) détectée(s) prêtes à injecter dans DM7 !\n");
        oss << "----------------------------------------------------------------------------------\n";
        for (size_t s = 0; s < shwScenes.size(); ++s) {
            oss << "Scene " << std::setw(3) << (s + 1) << " : \"" << shwScenes[s].sceneName << "\" | Stereo Links: "
                << shwScenes[s].linkCount << " | EQ: " << shwScenes[s].eqActive << " | Comp: " << shwScenes[s].dynActive << "\n";
        }
        self.previewTextView.string = [NSString stringWithUTF8String:oss.str().c_str()];
    } else if ([ext isEqualToString:@"scn"] || [ext isEqualToString:@"shw"]) {
        ShowParseResult parsed = parseM32SceneFile([url.path UTF8String]);
        std::ostringstream oss;
        oss << (self.isEnglish ? "Scene: \"" : "Scène : \"") << parsed.sceneName << "\" | Stereo Links: " << parsed.linkCount
            << (self.isEnglish ? " | Active EQs: " : " | EQ actives: ") << parsed.eqActive << " | Comp: " << parsed.dynActive << " | Sends: " << parsed.sendActive << "\n";
        oss << "----------------------------------------------------------------------------------\n";
        for (int i = 1; i <= 32; ++i) {
            const auto& st = parsed.strips["CH_" + std::to_string(i)];
            oss << "CH " << std::setw(2) << i << " | " << std::left << std::setw(14) << st.name
                << " | " << std::setw(6) << st.color << (st.stereoLinked ? " [ST]" : "     ")
                << " | Gain:" << std::right << std::setw(5) << std::fixed << std::setprecision(1) << st.gain << "dB"
                << " | 48V:" << (st.phantom48V ? "ON " : "OFF")
                << " | EQ:" << (st.eqOn ? "ON " : "OFF")
                << " | Comp:" << (st.comp.on ? "ON " : "OFF") << "\n";
        }
        self.previewTextView.string = [NSString stringWithUTF8String:oss.str().c_str()];
    } else {
        self.previewTextView.string = (self.isEnglish ? @"Yamaha DM7 (.dm7f) file ready for full extraction to Midas M32 (.scn)." : @"Fichier Yamaha DM7 (.dm7f) prêt pour extraction complète vers Midas M32 (.scn).");
    }
}

- (void)application:(NSApplication *)sender openFiles:(NSArray<NSString *> *)filenames {
    NSMutableArray<NSURL *> *urls = [NSMutableArray array];
    for (NSString *f in filenames) [urls addObject:[NSURL fileURLWithPath:f]];
    [self handleDroppedURLs:urls];
}

- (void)handleDroppedURLs:(NSArray<NSURL *> *)urls {
    NSMutableArray<NSURL *> *validFiles = [NSMutableArray array];
    NSFileManager *fm = [NSFileManager defaultManager];
    for (NSURL *u in urls) {
        BOOL isDir = NO;
        if ([fm fileExistsAtPath:u.path isDirectory:&isDir] && isDir) {
            NSArray *items = [fm contentsOfDirectoryAtURL:u includingPropertiesForKeys:nil options:NSDirectoryEnumerationSkipsHiddenFiles error:nil];
            for (NSURL *sub in items) {
                NSString *e = sub.pathExtension.lowercaseString;
                if ([e isEqualToString:@"scn"] || [e isEqualToString:@"shw"] || [e isEqualToString:@"dm7f"]) [validFiles addObject:sub];
            }
        } else {
            NSString *e = u.pathExtension.lowercaseString;
            if ([e isEqualToString:@"scn"] || [e isEqualToString:@"shw"] || [e isEqualToString:@"dm7f"]) [validFiles addObject:u];
        }
    }
    if (validFiles.count == 0) { self.convertButton.enabled = NO; return; }
    [validFiles sortUsingComparator:^NSComparisonResult(NSURL *a, NSURL *b) { return [a.lastPathComponent localizedStandardCompare:b.lastPathComponent]; }];
    self.batchURLs = validFiles;
    [self updatePreviewForURL:validFiles.firstObject];

    if (validFiles.count == 1) {
        NSURL *url = validFiles.firstObject;
        self.inputPathField.stringValue = url.path;
        NSString *ext = url.pathExtension.lowercaseString;
        NSString *basePath = [url.path stringByDeletingPathExtension];
        if ([ext isEqualToString:@"scn"] || [ext isEqualToString:@"shw"]) {
            self.directionLabel.stringValue = (self.isEnglish ? @"Direction: Midas M32 (.scn/.shw) -> Yamaha DM7 (.dm7f + Patch List)" : @"Sens : Midas M32 (.scn/.shw) -> Yamaha DM7 (.dm7f complet + Fiche Patch)");
            self.outputPathField.stringValue = [basePath stringByAppendingString:@"_DM7.dm7f"];
        } else {
            self.directionLabel.stringValue = (self.isEnglish ? @"Direction: Yamaha DM7 (.dm7f) -> Midas M32 (.scn)" : @"Sens : Yamaha DM7 (.dm7f) -> Midas M32 (.scn complet)");
            self.outputPathField.stringValue = [basePath stringByAppendingString:@"_M32.scn"];
        }
        self.outputPathField.enabled = YES;
    } else {
        self.inputPathField.stringValue = [NSString stringWithFormat:(self.isEnglish ? @"%lu files selected (Batch / Multi-Scene Show)" : @"%lu fichiers sélectionnés (Batch / Multi-Scènes)"), (unsigned long)validFiles.count];
        self.directionLabel.stringValue = [NSString stringWithFormat:(self.isEnglish ? @"Batch Mode: %lu files ready" : @"Mode Lot : %lu fichiers prêts"), (unsigned long)validFiles.count];
        NSURL *firstDir = [validFiles.firstObject URLByDeletingLastPathComponent];
        self.outputPathField.stringValue = [[firstDir URLByAppendingPathComponent:@"Show_Complet_DM7.dm7f"] path];
        self.outputPathField.enabled = YES;
    }
    self.convertButton.enabled = YES;
    self.statusLabel.stringValue = @"";
}

- (void)selectInputFile:(id)sender {
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    panel.canChooseFiles = YES; panel.canChooseDirectories = YES; panel.allowsMultipleSelection = YES;
    if ([panel runModal] == NSModalResponseOK) [self handleDroppedURLs:panel.URLs];
}

- (void)selectTemplateFile:(id)sender {
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    if ([panel runModal] == NSModalResponseOK) self.templatePathField.stringValue = panel.URL.path;
}

- (void)selectOutputFile:(id)sender {
    NSSavePanel *panel = [NSSavePanel savePanel];
    if ([panel runModal] == NSModalResponseOK) self.outputPathField.stringValue = panel.URL.path;
}

- (void)runConversion:(id)sender {
    std::string tplPath = [self.templatePathField.stringValue UTF8String];
    bool forceDante = (self.danteCheckBox.state == NSControlStateValueOn);
    bool mergeScenes = (self.mergeScenesCheckBox.state == NSControlStateValueOn);
    NSURL *lastOutURL = nil;
    int okCount = 0;

    if (mergeScenes && self.batchURLs.count > 1) {
        std::vector<ShowParseResult> allScenes;
        for (NSURL *u in self.batchURLs) {
            if ([u.pathExtension.lowercaseString isEqualToString:@"scn"]) {
                allScenes.push_back(parseM32SceneFile([u.path UTF8String]));
            }
        }
        std::string outPath = [self.outputPathField.stringValue UTF8String];
        if (writeDM7FromScenes(allScenes, outPath, tplPath, forceDante)) {
            okCount = static_cast<int>(allScenes.size());
            lastOutURL = [NSURL fileURLWithPath:[NSString stringWithUTF8String:outPath.c_str()]];
        }
    } else {
        for (NSURL *u in self.batchURLs) {
            std::string inPath = [u.path UTF8String];
            NSString *ext = u.pathExtension.lowercaseString;
            std::string outPath = (self.batchURLs.count == 1)
                ? [self.outputPathField.stringValue UTF8String]
                : [[[u.path stringByDeletingPathExtension] stringByAppendingString:([ext isEqualToString:@"scn"] ? @"_DM7.dm7f" : @"_M32.scn")] UTF8String];

            bool ok = false;
            if ([ext isEqualToString:@"shw"]) ok = writeDM7FromScenes(parseM32ShowFile(inPath), outPath, tplPath, forceDante);
            else if ([ext isEqualToString:@"scn"]) ok = convertM32ToDM7(inPath, outPath, tplPath, forceDante);
            else ok = convertDM7ToM32(inPath, outPath);
            if (ok) {
                okCount++;
                lastOutURL = [NSURL fileURLWithPath:[NSString stringWithUTF8String:outPath.c_str()]];
            }
        }
    }

    if (okCount > 0 && lastOutURL) {
        self.statusLabel.stringValue = [NSString stringWithFormat:(self.isEnglish ? @"%d scene(s) converted successfully!" : @"%d scène(s) convertie(s) avec succès !"), okCount];
        self.statusLabel.textColor = [NSColor systemGreenColor];
        [[NSWorkspace sharedWorkspace] activateFileViewerSelectingURLs:@[lastOutURL]];
        NSString *repPath = [lastOutURL.path stringByAppendingString:@"_Rapport.txt"];
        if ([[NSFileManager defaultManager] fileExistsAtPath:repPath]) {
            [[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:repPath]];
        }
    } else {
        self.statusLabel.stringValue = (self.isEnglish ? @"Conversion error." : @"Erreur lors de la conversion.");
        self.statusLabel.textColor = [NSColor systemRedColor];
    }
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender { return YES; }
@end

int main(int argc, const char * argv[]) {
    @autoreleasepool {
        if (argc > 1) {
            std::vector<std::string> args;
            for (int i = 0; i < argc; ++i) args.emplace_back(argv[i]);
            NSString *bBase = [[NSBundle mainBundle] pathForResource:@"base" ofType:@"dm7f"];
            std::string defTpl = bBase ? [bBase UTF8String] : "";
            int cliRet = runCliMode(args, defTpl);
            if (cliRet >= 0) return cliRet;
        }
        NSApplication *app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        AppDelegate *delegate = [[AppDelegate alloc] init];
        [app setDelegate:delegate];
        [app run];
    }
    return 0;
}
