import SwiftUI

struct ControllerMenuInput: Equatable {
    let number: Int
    let command: ControllerMenuButton.Command
}

/// Close the detail in a page before leaving the page.
func controllerMenuBack(hasDetail: Bool, hasPage: Bool, closeDetail: () -> Void,
                        popPage: () -> Void, closeMenu: () -> Void) {
    if hasDetail {
        closeDetail()
    } else if hasPage {
        popPage()
    } else {
        closeMenu()
    }
}

extension View {
    /// Shares an existing control's action with the controller navigation.
    func controllerMenuAction(
        _ id: String, adjust: ((Int) -> Void)? = nil, activate: @escaping () -> Void
    ) -> some View {
        modifier(ControllerMenuRow(id: id, adjust: adjust, activate: activate))
    }

    func controllerMenuToggle(_ id: String, value: Binding<Bool>) -> some View {
        controllerMenuAction(id) { value.wrappedValue.toggle() }
    }

    func controllerMenuPicker<Value: Equatable>(
        _ id: String, selection: Binding<Value>, choices: [Value]
    ) -> some View {
        let adjust: (Int, Bool) -> Void = { step, wraps in
            guard let first = choices.first else { return }
            guard let index = choices.firstIndex(of: selection.wrappedValue) else {
                selection.wrappedValue = first
                return
            }
            let next = index + step
            selection.wrappedValue = wraps && next == choices.count
                ? first : choices[min(max(next, 0), choices.count - 1)]
        }
        return controllerMenuAction(id, adjust: { adjust($0, false) }) { adjust(1, true) }
    }

    /// IDs supplied by a list include its rows before they come into view.
    func controllerMenuNavigation(rows: [String], isActive: Bool, input: ControllerMenuInput?) -> some View {
        modifier(ControllerMenuNavigation(rows: rows, isActive: isActive, input: input))
    }
}

private extension EnvironmentValues {
    @Entry var controllerMenuSelection: String?
    @Entry var controllerMenuInput: ControllerMenuInput?
}

private struct ControllerMenuRow: ViewModifier {
    @Environment(\.controllerMenuSelection) private var selected
    @Environment(\.controllerMenuInput) private var input
    @Environment(\.isEnabled) private var isEnabled
    let id: String
    let adjust: ((Int) -> Void)?
    let activate: () -> Void

    func body(content: Content) -> some View {
        content
            .background {
                if selected == id {
                    RoundedRectangle(cornerRadius: 8).fill(Color.accentColor.opacity(0.22))
                }
            }
            .id(id)
            .onChange(of: input) {
                guard isEnabled, selected == id else { return }
                switch input?.command {
                case .accept: activate()
                case .left: adjust?(-1)
                case .right: adjust?(1)
                default: break
                }
            }
    }
}

private struct ControllerMenuNavigation: ViewModifier {
    let rows: [String]
    let isActive: Bool
    let input: ControllerMenuInput?
    @State private var selected: String?

    func body(content: Content) -> some View {
        ScrollViewReader { scroll in
            content
                .environment(\.controllerMenuSelection, isActive ? selected : nil)
                .environment(\.controllerMenuInput, isActive ? input : nil)
                .onChange(of: rows) { selectFirst() }
                .onChange(of: isActive, initial: true) { selectFirst() }
                .onChange(of: selected) {
                    if let selected, isActive { scroll.scrollTo(selected) }
                }
                .onChange(of: input) {
                    if isActive, let input { move(input.command) }
                }
        }
    }

    private func selectFirst() {
        if isActive, !rows.contains(where: { $0 == selected }) {
            selected = rows.first
        }
    }

    private func move(_ command: ControllerMenuButton.Command) {
        guard let index = rows.firstIndex(where: { $0 == selected }) else { return }
        switch command {
        case .up: selected = rows[max(index - 1, 0)]
        case .down: selected = rows[min(index + 1, rows.count - 1)]
        default: break
        }
    }
}
