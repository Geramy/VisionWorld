import SwiftUI

/// Opens the first step of the welcome again, to change the name and look.
struct AvatarButton: View {
    let entrance: Entrance

    var body: some View {
        Button(MenuPage.avatar.title, systemImage: MenuPage.avatar.symbol) {
            entrance.welcome.open(at: .look)
        }
    }
}
