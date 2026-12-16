import SwiftUI

extension MenuPage {
    static let inventory = MenuPage(
        "inventory", title: "Inventory", symbol: "backpack.fill", isOnlyInWorld: true
    ) { InventoryPage() }
}

private struct InventoryPage: View {
    @Environment(Entrance.self) private var entrance
    @State private var model: InventoryModel?

    var body: some View {
        Group {
            if let model {
                InventoryContent(model: model)
            } else {
                // Without anything to show, the task would never begin.
                ProgressView()
            }
        }
        .task {
            let model = InventoryModel(entrance.engine.inventory)
            model.onGoing = { entrance.closeMenu() }
            self.model = model
            async let drill: Void = InventoryDrill().run(model)
            await model.follow()
            await drill
        }
    }
}

private struct InventoryContent: View {
    @Environment(Entrance.self) private var entrance
    @Bindable var model: InventoryModel
    @AppStorage("InventoryTiles") private var showsTiles = false
    @State private var isChoosingFile = UserDefaults.standard.string(forKey: "DrillInventory") == "import"

    var body: some View {
        Group {
            if let view = model.view, view.isConnected || !view.entries.isEmpty {
                if view.isGuest {
                    ContentUnavailableView(
                        "You are here as a guest", systemImage: "person.crop.circle.badge.questionmark",
                        description: Text("Nothing can be kept for guests. Leave the world and enter it again. If that does not help, restart the \(DeviceWords.name) and unlock it first."))
                } else {
                    folder(view)
                }
            } else {
                ContentUnavailableView(
                    LocalizedStringKey(entrance.engine.connectionText), systemImage: "wifi.slash",
                    description: Text("You see your things here once you are connected."))
            }
        }
        .asks(model)
        .choosesFile($isChoosingFile, for: entrance.engine.importing) { showImport() }
        .sheet(item: $model.note) { NoteEditor(model: model, note: $0) }
        .sheet(item: $model.rights) { RightsSheet(model: model, draft: $0) }
        .sheet(item: $model.giving) {
            GiveSheet(model: model, giving: $0, friends: entrance.engine.friends.everyone)
        }
    }

    private func showImport() { entrance.menu.pages.append(MenuPage.importing.id) }

    private func folder(_ view: VWInventoryView) -> some View {
        VStack(spacing: 0) {
            #if os(macOS)
            macToolbar(view)
            Divider()
            #endif
            if let gift = view.gifts.first {
                GiftBar(model: model, gift: gift, othersWaiting: view.gifts.count - 1)
            }
            if !view.isSearch {
                PathBar(model: model, path: view.path)
            }
            EntryList(model: model, view: view, showsTiles: showsTiles)
                .overlay { if view.entries.isEmpty { nothing(in: view) } }
            if let carried = model.carried {
                CarryBar(model: model, carried: carried, canPutDown: !view.isSearch && !view.isInTrash)
            } else if model.chosen != nil {
                ChoiceBar(model: model, view: view)
            }
        }
        #if !os(macOS)
        .searchable(text: $model.search, prompt: "Search everything")
        .phoneMayType(into: $model.search, PhoneField(label: "Search everything in your inventory"))
        .toolbar {
            ToolbarItem(placement: .primaryAction) {
                if !view.isConnected {
                    Image(systemName: "wifi.slash").accessibilityLabel("No connection")
                } else if model.isBusy || !view.isComplete {
                    ProgressView().controlSize(.small)
                }
            }
            ToolbarItem(placement: .primaryAction) { viewMenu(view) }
            ToolbarItem(placement: .primaryAction) { newMenu }
        }
        #endif
    }

    #if os(macOS)
    private func macToolbar(_ view: VWInventoryView) -> some View {
        HStack(spacing: 8) {
            HStack(spacing: 6) {
                Image(systemName: "magnifyingglass")
                    .foregroundStyle(.secondary)
                TextField("Search everything", text: $model.search)
                    .textFieldStyle(.plain)
                if !model.search.isEmpty {
                    Button { model.search = "" } label: {
                        Image(systemName: "xmark.circle.fill")
                            .foregroundStyle(.secondary)
                    }
                    .buttonStyle(.plain)
                }
            }
            .padding(.horizontal, 10)
            .padding(.vertical, 6)
            .background(.white.opacity(0.08), in: .capsule)
            if !view.isConnected {
                Image(systemName: "wifi.slash").accessibilityLabel("No connection")
            } else if model.isBusy || !view.isComplete {
                ProgressView().controlSize(.small)
            }
            viewMenu(view)
                .menuStyle(.borderlessButton)
                .fixedSize()
            newMenu
                .menuStyle(.borderlessButton)
                .fixedSize()
        }
        .padding(.horizontal, 14)
        .padding(.vertical, 10)
    }
    #endif

    @ViewBuilder
    private func nothing(in view: VWInventoryView) -> some View {
        if !view.isComplete {
            ProgressView()
        } else if view.isSearch {
            ContentUnavailableView.search(text: model.search)
        } else if view.path.last?.number == .things {
            ContentUnavailableView {
                Label("Nothing here yet", systemImage: "cube")
            } description: {
                Text("Bring something of your own into the world.")
            } actions: {
                importButton.buttonStyle(.borderedProminent)
            }
        } else {
            ContentUnavailableView(
                "Nothing here yet", systemImage: view.isInTrash ? "trash" : "folder",
                description: view.isInTrash ? nil : Text("Press + to write a note or to keep the place where you stand."))
        }
    }

    private var importButton: some View {
        Button("Import", systemImage: "square.and.arrow.down") {
            if entrance.engine.importing.view.stage == .nothing {
                isChoosingFile = true
            } else {
                showImport()
            }
        }
    }

    private var newMenu: some View {
        Menu("New", systemImage: "plus") {
            Button("Write a note", systemImage: "note.text") { model.writeNewNote() }
            Button("Keep this place", systemImage: "mappin.and.ellipse") { model.question = .place }
            Button("New folder", systemImage: "folder.badge.plus") { model.question = .newFolder }
            importButton
        }
    }

    private func viewMenu(_ view: VWInventoryView) -> some View {
        Menu("Show", systemImage: "line.3.horizontal.decrease") {
            Button("Choose several", systemImage: "checkmark.circle") { model.chosen = [] }
                .disabled(view.entries.allSatisfy(\.isHome))
            Picker("Look", selection: $showsTiles) {
                Label("List", systemImage: "list.bullet").tag(false)
                Label("Tiles", systemImage: "square.grid.2x2").tag(true)
            }
            Picker("Order", selection: $model.sort) {
                Text("By name").tag(VWEntrySort.name)
                Text("Newest first").tag(VWEntrySort.newest)
                Text("By kind").tag(VWEntrySort.kind)
            }
            if view.isInTrash {
                Button("Empty the trash", systemImage: "trash.slash", role: .destructive) {
                    model.question = .emptyTrash
                }
            }
        }
    }
}
