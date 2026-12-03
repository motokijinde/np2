/**
 * @file	newdiskdlg.m
 * @brief	Implementation of the new disk dialog (macOS)
 */

#include "compiler.h"
#include "newdiskdlg.h"
#include "dosio.h"
#include "pccore.h"
#include "fdd/fddfile.h"

/* newdisk_hdi() に渡す種類と容量 (fdd/sxsihdd.c の sasihdd[] の並び) */
static const struct {
	UINT type;
	const char *label;
} s_hdis[] = {
	{0, "5MB"}, {1, "10MB"}, {2, "15MB"}, {3, "20MB"}, {5, "30MB"}, {6, "40MB"},
};

/* NHD の容量の候補と範囲 (Windows 版と同じ) */
static NSString * const s_nhdsizes[] = {@"20", @"41", @"65", @"80", @"128"};
enum {
	NHD_MINSIZE = 5,
	NHD_MAXSIZE = 512
};

static NSString * const s_exts[] = {@"hdi", @"nhd", @"d88"};

/**
 * 保存ダイアログの下に付ける、形式ごとの設定欄
 */
@interface NewDiskAccessory : NSObject
@property (strong) NSSavePanel *panel;
@property (strong) NSStackView *view;
@property (strong) NSPopUpButton *format;
@property (strong) NSPopUpButton *hdiSize;
@property (strong) NSComboBox *nhdSize;
@property (strong) NSPopUpButton *fdType;
@property (strong) NSTextField *label;
@property (strong) NSArray<NSView *> *rows;
@end

static NSStackView *makeRow(NSString *title, NSArray<NSView *> *views)
{
	NSMutableArray<NSView *> *all = [NSMutableArray arrayWithObject:[NSTextField labelWithString:title]];
	[all addObjectsFromArray:views];
	return [NSStackView stackViewWithViews:all];
}

@implementation NewDiskAccessory

- (instancetype)initWithPanel:(NSSavePanel *)panel
{
	self = [super init];
	_panel = panel;

	_format = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
	[_format addItemsWithTitles:@[@"HDI (SASI HDD)", @"NHD (HDD)", @"D88 (Floppy)"]];
	_format.target = self;
	_format.action = @selector(formatChanged:);

	_hdiSize = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
	for (size_t i = 0; i < SDL_arraysize(s_hdis); i++)
	{
		[_hdiSize addItemWithTitle:[NSString stringWithUTF8String:s_hdis[i].label]];
	}
	[_hdiSize selectItemAtIndex:3];

	_nhdSize = [[NSComboBox alloc] initWithFrame:NSMakeRect(0, 0, 80, 26)];
	[_nhdSize addItemsWithObjectValues:[NSArray arrayWithObjects:s_nhdsizes count:SDL_arraysize(s_nhdsizes)]];
	_nhdSize.stringValue = s_nhdsizes[0];
	[_nhdSize.widthAnchor constraintEqualToConstant:80].active = YES;

	_fdType = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
	[_fdType addItemsWithTitles:@[@"2DD", @"2HD"]];
	if (np2cfg.usefd144)
	{
		[_fdType addItemWithTitle:@"1.44MB"];
	}
	[_fdType selectItemAtIndex:1];

	_label = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 160, 22)];
	_label.placeholderString = @"(16 bytes)";
	[_label.widthAnchor constraintEqualToConstant:160].active = YES;

	NSString *nhdRange = [NSString stringWithFormat:@"MB (%d-%dMB)", NHD_MINSIZE, NHD_MAXSIZE];
	_rows = @[
		makeRow(@"Size:", @[_hdiSize]),
		makeRow(@"Size:", @[_nhdSize, [NSTextField labelWithString:nhdRange]]),
		makeRow(@"Type:", @[_fdType, [NSTextField labelWithString:@"Label:"], _label]),
	];

	NSMutableArray<NSView *> *views = [NSMutableArray arrayWithObject:makeRow(@"Format:", @[_format])];
	[views addObjectsFromArray:_rows];
	_view = [NSStackView stackViewWithViews:views];
	_view.orientation = NSUserInterfaceLayoutOrientationVertical;
	_view.alignment = NSLayoutAttributeLeading;
	_view.edgeInsets = NSEdgeInsetsMake(8, 8, 8, 8);
	[self formatChanged:nil];
	return self;
}

- (void)formatChanged:(id)sender
{
	NSInteger kind = _format.indexOfSelectedItem;
	for (NSInteger i = 0; i < (NSInteger)_rows.count; i++)
	{
		_rows[i].hidden = (i != kind);
	}
	/* 拡張子は allowedFileTypes で自動的に付く */
	_panel.allowedFileTypes = @[s_exts[kind]];
}

/* ディスク名を Shift-JIS で 16 バイト以内に切り詰める */
- (NSString *)trimmedLabel
{
	NSString *src = _label.stringValue;
	NSMutableString *dst = [NSMutableString string];
	__block NSUInteger bytes = 0;
	[src enumerateSubstringsInRange:NSMakeRange(0, src.length)
							options:NSStringEnumerationByComposedCharacterSequences
						 usingBlock:^(NSString *ch, NSRange r1, NSRange r2, BOOL *stop) {
		NSData *sjis = [ch dataUsingEncoding:NSShiftJISStringEncoding];
		if ((sjis == nil) || (bytes + sjis.length > 16))
		{
			*stop = YES;
			return;
		}
		bytes += sjis.length;
		[dst appendString:ch];
	}];
	return dst;
}

@end

/**
 * 保存先と形式を選ぶ
 * @param[out] path 保存先のパス
 * @param[in] size path のサイズ
 * @param[out] param 選ばれた形式と設定
 * @retval TRUE 選ばれた
 * @retval FALSE キャンセルされた
 */
BOOL newdiskdlg_select(char *path, int size, NEWDISKPARAM *param)
{
	NSSavePanel *panel = [NSSavePanel savePanel];
	panel.title = @"New disk image";
	panel.nameFieldStringValue = @"newdisk";
	panel.showsTagField = NO;

	char dir[MAX_PATH];
	file_cpyname(dir, file_getcd(""), sizeof(dir));
	panel.directoryURL = [NSURL fileURLWithPath:[NSString stringWithUTF8String:dir]];

	NewDiskAccessory *accessory = [[NewDiskAccessory alloc] initWithPanel:panel];
	panel.accessoryView = accessory.view;

	if ([panel runModal] != NSModalResponseOK)
	{
		return FALSE;
	}
	file_cpyname(path, panel.URL.fileSystemRepresentation, size);

	ZeroMemory(param, sizeof(*param));
	param->kind = (UINT)accessory.format.indexOfSelectedItem;
	param->hddtype = s_hdis[accessory.hdiSize.indexOfSelectedItem].type;
	param->hddsize = (UINT)MIN(MAX(accessory.nhdSize.intValue, NHD_MINSIZE), NHD_MAXSIZE);
	switch (accessory.fdType.indexOfSelectedItem)
	{
		case 0:
			param->fdtype = DISKTYPE_2DD << 4;
			break;

		case 1:
			param->fdtype = DISKTYPE_2HD << 4;
			break;

		default:
			param->fdtype = (DISKTYPE_2HD << 4) + 1;
			break;
	}
	file_cpyname(param->label, accessory.trimmedLabel.UTF8String, sizeof(param->label));
	return TRUE;
}
