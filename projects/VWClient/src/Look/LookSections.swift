import SwiftUI

/// Chooses which part of the look LookSections shows.
struct LookPartPicker: View {
    @Bindable var model: LookModel

    var choices: [LookPart] {
        guard model.state?.sliderGroups.isEmpty == false else { return [] }
        return LookPart.allCases.filter { $0 != .skin || model.offersSkins }
    }

    var body: some View {
        if !choices.isEmpty {
            Picker("Change", selection: $model.part) {
                ForEach(choices, id: \.self) { Text($0.title) }
            }
            .pickerStyle(.segmented)
            .controllerMenuPicker("part", selection: $model.part, choices: choices)
        }
    }
}

/// The sliders or colors of one part of the look, for a Form.
struct LookSections: View {
    let model: LookModel
    let state: VWLookState

    var controllerRows: [String] {
        let clothes = state.clothes.map { "clothes-\($0.number)" }
        let colors = state.choices.map { "color-\($0.part)" }
        let skin = model.offersSkins ? SkinSection.controllerRows(worn: state.wearsPaintedSkin) : []
        if state.sliderGroups.isEmpty { return clothes + colors + skin }
        switch model.part {
        case .body, .face:
            return groups.flatMap { group in
                ["group-\(group.title)"] + (isOpen(group.title).wrappedValue
                    ? group.sliders.map { "slider-\($0.number)" } : [])
            }
        case .clothes: return clothes + state.choices.filter(\.isOfClothes).map { "color-\($0.part)" }
        case .colors: return state.choices.filter { !$0.isOfClothes }.map { "color-\($0.part)" }
        case .skin: return skin
        }
    }

    private var groups: [VWSliderGroup] { state.sliderGroups.filter { $0.isOfFace == (model.part == .face) } }

    var body: some View {
        if state.sliderGroups.isEmpty {
            clothes
            colors(of: state.choices)
            if model.offersSkins { SkinSection(model: model, isWorn: state.wearsPaintedSkin) }
        } else {
            switch model.part {
            case .body, .face: sliders(in: groups)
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
                    let wear = { model.change { $0.choose(clothes: set.number) } }
                    Button(action: wear) {
                        HStack {
                            Text(LocalizedStringKey(set.title))
                            Spacer()
                            if set.areWorn { Image(systemName: "checkmark") }
                        }
                        .contentShape(.rect)
                    }
                    .accessibilityAddTraits(set.areWorn ? .isSelected : [])
                    .controllerMenuAction("clothes-\(set.number)", activate: wear)
                }
            }
        }
    }

    private func colors(of choices: [VWColorChoice]) -> some View {
        ForEach(choices, id: \.part) { choice in
            Section(LocalizedStringKey(choice.title)) {
                let colors = choice.colors.map(\.uint32Value)
                let current = Binding(get: { choice.chosen.uint32Value },
                                      set: { color in model.change { $0.choose(color: color, part: choice.part) } })
                ColorRow(colors: colors, chosen: choice.chosen.uint32Value) { current.wrappedValue = $0 }
                    .controllerMenuPicker("color-\(choice.part)", selection: current, choices: colors)
            }
        }
    }

    private func sliders(in groups: [VWSliderGroup]) -> some View {
        Section {
            ForEach(groups, id: \.title) { group in
                let expanded = isOpen(group.title)
                DisclosureGroup(LocalizedStringKey(group.title), isExpanded: expanded) {
                    ForEach(group.sliders, id: \.number) { slider in
                        LookSliderRow(slider: slider) { amount, isDragging in
                            model.change { $0.slide(slider.number, to: amount, isDragging: isDragging) }
                        }
                    }
                }
                .controllerMenuToggle("group-\(group.title)", value: expanded)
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
