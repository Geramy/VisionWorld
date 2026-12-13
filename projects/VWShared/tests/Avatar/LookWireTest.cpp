#include <VWShared/Avatar/LookWire.hpp>

#include <gtest/gtest.h>

#include <random>
#include <vector>

namespace vw::avatar {
namespace {

AvatarLook changed() {
    AvatarLook look;
    EXPECT_TRUE(look.set_person("gita"));
    look.set_slider(LookSlider::Height, -1.0F);
    look.set_slider(LookSlider::Belly, 0.37F);
    look.wear(LookSlot::Skin, {.id = {}, .tint = 0xC0'88'62});
    look.wear(LookSlot::Shoes, {.id = LookItemId{70'000}, .tint = 0x00'00'00});
    return look;
}

struct Rows {
    std::string person = "ada";
    std::vector<wire::SliderSetting> sliders;
    std::vector<wire::SlotSetting> slots;
    std::vector<std::uint8_t> painted_skin{};

    [[nodiscard]] bool is_accepted() const {
        flatbuffers::FlatBufferBuilder builder;
        const auto name = builder.CreateString(person);
        const auto slider_rows = builder.CreateVectorOfStructs(sliders);
        const auto slot_rows = builder.CreateVectorOfStructs(slots);
        const auto skin = painted_skin.empty() ? 0 : builder.CreateVector(painted_skin);
        builder.Finish(wire::CreateLook(builder, name, slider_rows, slot_rows, skin));
        return LookWire::from_bytes(std::as_bytes(builder.GetBufferSpan())).has_value();
    }
};

TEST(LookWireTest, ArrivesAsItWas) {
    EXPECT_EQ(LookWire::from_bytes(LookWire::to_bytes(changed())), changed());
    EXPECT_EQ(LookWire::from_bytes(LookWire::to_bytes({})), AvatarLook{});
}

TEST(LookWireTest, NamesAPaintedSkin) {
    auto look = changed();
    look.set_painted_skin(Sha256::of({}));
    EXPECT_EQ(LookWire::from_bytes(LookWire::to_bytes(look)), look);
    EXPECT_NE(LookWire::from_bytes(LookWire::to_bytes(look)), changed());
}

TEST(LookWireTest, AnyLookIsSmall) {
    AvatarLook look;
    ASSERT_TRUE(look.set_person(std::string(AvatarLook::kMaxPersonName, 'x')));
    for (std::size_t i = 0; i < Skeleton::kSliders.size(); ++i) {
        look.set_slider(Skeleton::kSliders.id_at(i), 1.0F);
    }
    for (std::size_t i = 0; i < Skeleton::kSlots.size(); ++i) {
        look.wear(Skeleton::kSlots.id_at(i), {LookItemId{1}, 1});
    }
    EXPECT_EQ(LookWire::from_bytes(LookWire::to_bytes(look)), look);
    EXPECT_LE(LookWire::to_bytes(look).size(), 400U);
}

TEST(LookWireTest, ValuesThatCannotBeAreRefused) {
    EXPECT_TRUE((Rows{"ada", {{0, 127}, {1, -127}}, {{0, 0, 0xFF'FF'FF}}}.is_accepted()));
    EXPECT_TRUE((Rows{"ada", {}, {}, std::vector<std::uint8_t>(32)}.is_accepted()));
    EXPECT_FALSE((Rows{"ada", {}, {}, std::vector<std::uint8_t>(31)}.is_accepted()));
    EXPECT_FALSE((Rows{"../ada", {}, {}}.is_accepted()));
    EXPECT_FALSE((Rows{"Ada", {}, {}}.is_accepted()));
    EXPECT_FALSE((Rows{std::string(AvatarLook::kMaxPersonName + 1, 'x'), {}, {}}.is_accepted()));
    EXPECT_FALSE((Rows{"ada", {{200, 1}}, {}}.is_accepted()));
    EXPECT_FALSE((Rows{"ada", {{0, -128}}, {}}.is_accepted()));
    EXPECT_FALSE((Rows{"ada", {{1, 5}, {1, 6}}, {}}.is_accepted())) << "twice the same";
    EXPECT_FALSE((Rows{"ada", {}, {{16, 0, 0}}}.is_accepted()));
    EXPECT_FALSE((Rows{"ada", {}, {{0, 0, 0x1'00'00'00}}}.is_accepted()));
}

TEST(LookWireTest, SlidersWithOneDirectionDoNotGoTheOtherWay) {
    const auto age = static_cast<std::uint8_t>(LookSlider::Age);
    EXPECT_TRUE((Rows{"ada", {{age, 127}}, {}}.is_accepted()));
    EXPECT_FALSE((Rows{"ada", {{age, -1}}, {}}.is_accepted()));
}

TEST(LookWireTest, DamagedBytesDoNoHarm) {
    const auto whole = LookWire::to_bytes(changed());
    for (std::size_t length = 0; length < whole.size(); ++length) {
        (void)LookWire::from_bytes(ByteView{whole}.first(length));
    }
    std::mt19937 random{1};
    for (int attempt = 0; attempt < 20'000; ++attempt) {
        auto bytes = whole;
        for (int change = 0; change < 3; ++change) {
            bytes[random() % bytes.size()] = static_cast<std::byte>(random());
        }
        if (const auto look = LookWire::from_bytes(bytes)) {
            EXPECT_EQ(LookWire::from_bytes(LookWire::to_bytes(*look)), look);
        }
    }
}

}  // namespace
}  // namespace vw::avatar
