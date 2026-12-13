/// All pages, in the order in which the menu lists them. To add one, write its file
/// in Pages and name it here.
@MainActor
enum MenuPages {
    static let all: [MenuPage] = [
        .avatar,
        .people,
        .friends,
        .chat,
        .inventory,
        .settings,
        .moving,
        .about,
        .notices,
        .claim,
        .rename,
    ]

    static var listed: [MenuPage] { all.filter(\.isListed) }

    static var atTheEntrance: [MenuPage] { listed.filter { !$0.isOnlyInWorld } }

    static func page(_ id: String) -> MenuPage? { all.first { $0.id == id } }
}
