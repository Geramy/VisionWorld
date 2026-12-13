#include <VWClient/Options/MakeOptionPage.hpp>

#include <VWClientCore/Options/OptionBoard.hpp>

#include <utility>

@implementation VWOptionRow

- (instancetype)initWithRow:(const vw::client::OptionPage::Row&)row {
    if (self = [super init]) {
        _name = @(row.name.c_str());
        _symbol = @(row.symbol.c_str());
        _squareMetresWide = row.square_metres_wide;
    }
    return self;
}

@end

@implementation VWOptionPage

- (instancetype)initWithPage:(const vw::client::OptionPage&)page {
    if (self = [super init]) {
        _number = page.number;
        _title = @(page.title.c_str());
        _city = @(page.city.c_str());
        _metresAway = page.metres_away;
        _note = @(page.note.c_str());
        NSMutableArray<VWOptionRow*>* rows = [NSMutableArray array];
        for (const auto& row : page.rows) {
            [rows addObject:[[VWOptionRow alloc] initWithRow:row]];
        }
        _rows = rows;
    }
    return self;
}

+ (CGFloat)width {
    return vw::client::OptionLook::kWidth;
}

+ (CGFloat)titleHeight {
    return vw::client::OptionLook::kTitle;
}

+ (CGFloat)noteHeight {
    return vw::client::OptionLook::kNote;
}

+ (CGFloat)rowHeight {
    return vw::client::OptionLook::kRow;
}

+ (CGFloat)gap {
    return vw::client::OptionLook::kGap;
}

@end

namespace vw::client {

VWOptionPage* make_option_page(const OptionPage& page) {
    return [[VWOptionPage alloc] initWithPage:page];
}

}  // namespace vw::client
