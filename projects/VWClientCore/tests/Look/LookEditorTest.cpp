#include <VWClientCore/Look/LookEditor.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using avatar::AvatarLook;
using avatar::LookSlider;
using avatar::LookSlot;

AvatarLook person(std::string_view name) {
    AvatarLook look;
    EXPECT_TRUE(look.set_person(name));
    return look;
}

AvatarLook with_skin(AvatarLook look, std::uint32_t tint) {
    look.wear(LookSlot::Skin, {.id = {}, .tint = tint});
    return look;
}

TEST(LookEditorTest, UndoGoesBackStepByStep) {
    LookEditor editor{person("ada")};
    EXPECT_FALSE(editor.can_undo());
    editor.change(with_skin(editor.look(), 1));
    editor.change(with_skin(editor.look(), 2));
    editor.undo();
    EXPECT_EQ(editor.look(), with_skin(person("ada"), 1));
    editor.undo();
    EXPECT_EQ(editor.look(), person("ada"));
    EXPECT_FALSE(editor.can_undo());
    editor.undo();
    EXPECT_EQ(editor.look(), person("ada"));
}

TEST(LookEditorTest, ChangingNothingIsNoStep) {
    LookEditor editor{person("ada")};
    editor.change(editor.look());
    EXPECT_FALSE(editor.can_undo());
    EXPECT_FALSE(editor.is_changed());
}

TEST(LookEditorTest, OneDragIsOneStep) {
    LookEditor editor{person("ada")};
    const auto drag_to = [&](float amount) {
        auto next = editor.look();
        next.set_slider(LookSlider::Height, amount);
        editor.change(std::move(next), true);
    };
    drag_to(0.1F);
    drag_to(0.2F);
    drag_to(0.3F);
    editor.change(with_skin(editor.look(), 5));
    drag_to(0.5F);
    editor.undo();
    EXPECT_NEAR(editor.look().slider(LookSlider::Height), 0.3F, 0.01F);
    editor.undo();
    editor.undo();
    EXPECT_EQ(editor.look(), person("ada"));
}

TEST(LookEditorTest, ResetKeepsThePersonAndCanBeUndone) {
    LookEditor editor{with_skin(person("ada"), 7)};
    editor.reset();
    EXPECT_EQ(editor.look(), person("ada"));
    editor.undo();
    EXPECT_EQ(editor.look(), with_skin(person("ada"), 7));
}

TEST(LookEditorTest, CancelGoesBackToWhatWasSaved) {
    LookEditor editor{person("ada")};
    editor.change(person("ben"));
    EXPECT_TRUE(editor.is_changed());
    EXPECT_EQ(editor.save(), person("ben"));
    EXPECT_FALSE(editor.is_changed());
    editor.change(person("chen"));
    editor.cancel();
    EXPECT_EQ(editor.look(), person("ben"));
    EXPECT_FALSE(editor.can_undo());
}

TEST(LookEditorTest, WhoNeverChoseGetsAProposalThatCanBeSaved) {
    LookEditor editor{{}, person("ada")};
    EXPECT_TRUE(editor.is_changed());
    EXPECT_FALSE(editor.can_undo());
    editor.change(person("ben"));
    editor.cancel();
    EXPECT_EQ(editor.look(), person("ada"));
    editor.save();
    EXPECT_FALSE(editor.is_changed());
}

}  // namespace
}  // namespace vw::client
