import SwiftUI

extension View {
    /// Shares an existing control's action with the controller navigation.
    func controllerMenuAction(
        _ id: String, adjust: ((Int) -> Void)? = nil, activate: @escaping () -> Void
    ) -> some View {
        modifier(ControllerMenuRow(id: id, adjust: adjust, activate: activate))
    }

    /// IDs supplied by a list include its rows before they come into view.
    func controllerMenuNavigation(_ menu: WorldMenu, page: String?, rows: [String]) -> some View {
        modifier(ControllerMenuNavigation(menu: menu, page: page, rows: rows))
    }
}

private extension EnvironmentValues {
    @Entry var controllerMenuSelection: String?
    @Entry var controllerMenuInput: WorldMenu.ControllerInput?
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
    let menu: WorldMenu
    let page: String?
    let rows: [String]
    @State private var selected: String?

    private var isActive: Bool { menu.controllerIsActive && menu.pages.last == page }

    func body(content: Content) -> some View {
        ScrollViewReader { scroll in
            content
                .environment(\.controllerMenuSelection, isActive ? selected : nil)
                .environment(\.controllerMenuInput, isActive && menu.controllerInput?.page == page ? menu.controllerInput : nil)
                .onChange(of: rows) { selectFirst() }
                .onChange(of: isActive, initial: true) { selectFirst() }
                .onChange(of: selected) {
                    if let selected, isActive { scroll.scrollTo(selected) }
                }
                .onChange(of: menu.controllerInput) {
                    if isActive, let input = menu.controllerInput, input.page == page {
                        move(input.command)
                    }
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
