import SwiftUI

/// Chooses which part of the look LookSections shows.
struct LookPartPicker: View {
    @Bindable var model: LookModel

    var body: some View {
        if model.state?.sliderGroups.isEmpty == false {
            Picker("Change", selection: $model.part) {
                ForEach(LookPart.allCases.filter { $0 != .skin || model.offersSkins }, id: \.self) { Text($0.title) }
            }
            .pickerStyle(.segmented)
        }
    }
}

/// The sliders or colors of one part of the look, for a Form.
struct LookSections: View {
    let model: LookModel
    let state: VWLookState

    var body: some View {
        if state.sliderGroups.isEmpty {
            clothes
            colors(of: state.choices)
            if model.offersSkins { SkinSection(model: model, isWorn: state.wearsPaintedSkin) }
        } else {
            switch model.part {
            case .body, .face: sliders(in: state.sliderGroups.filter { $0.isOfFace == (model.part == .face) })
            case .clothes:
                clothes
                colors(of: state.choices.filter(\.isOfClothes))
            case .colors: colors(of: state.choices.filter { !$0.isOfClothes })
            case .skin: SkinSection(model: model, isWorn: state.wearsPaintedSkin)
            }
        }
    }

    @ViewBuilder private var clothes: some View {
        if !state.clothes.isEmpty {
            Section {
                ForEach(state.clothes, id: \.number) { set in
                    Button { model.change { $0.choose(clothes: set.number) } } label: {
                        HStack {
                            Text(LocalizedStringKey(set.title))
                            Spacer()
                            if set.areWorn { Image(systemName: "checkmark") }
                        }
                        .contentShape(.rect)
                    }
                    .accessibilityAddTraits(set.areWorn ? .isSelected : [])
                }
            }
        }
    }

    private func colors(of choices: [VWColorChoice]) -> some View {
        ForEach(choices, id: \.part) { choice in
            Section(LocalizedStringKey(choice.title)) {
                ColorRow(colors: choice.colors.map(\.uint32Value), chosen: choice.chosen.uint32Value) { color in
                    model.change { $0.choose(color: color, part: choice.part) }
                }
            }
        }
    }

    private func sliders(in groups: [VWSliderGroup]) -> some View {
        Section {
            ForEach(groups, id: \.title) { group in
                DisclosureGroup(LocalizedStringKey(group.title), isExpanded: isOpen(group.title)) {
                    ForEach(group.sliders, id: \.number) { slider in
                        LookSliderRow(slider: slider) { amount, isDragging in
                            model.change { $0.slide(slider.number, to: amount, isDragging: isDragging) }
                        }
                    }
                }
            }
        }
    }

    private func isOpen(_ group: String) -> Binding<Bool> {
        Binding {
            model.open.contains(group)
        } set: { isOpen in
            if isOpen { model.open.insert(group) } else { model.open.remove(group) }
        }
    }
}
