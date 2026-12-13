import SwiftUI

/// Chooses the friend who is to get something.
struct GiveSheet: View {
    let model: InventoryModel
    let giving: InventoryModel.Giving
    let friends: [VWFriend]

    @Environment(\.dismiss) private var dismiss

    private var people: [VWFriend] { friends.filter { $0.state == .friends } }

    var body: some View {
        NavigationStack {
            List {
                Section {
                    ForEach(people, id: \.person) { friend in
                        Button {
                            model.give(giving, to: friend.person)
                            dismiss()
                        } label: {
                            Label {
                                Text(verbatim: friend.name)
                            } icon: {
                                Image(systemName: "person.fill").foregroundStyle(.secondary)
                            }
                            .frame(maxWidth: .infinity, minHeight: 44, alignment: .leading)
                        }
                    }
                } footer: {
                    if !people.isEmpty {
                        Text(consequence)
                    }
                }
            }
            .overlay {
                if people.isEmpty {
                    ContentUnavailableView(
                        "You have no friends here yet", systemImage: "person.2",
                        description: Text("\(DeviceWords.askAboutSomeone), and choose \u{201C}Ask to be friends\u{201D}."))
                }
            }
            .navigationTitle("Give to a friend")
            .fitsASheet()
            .toolbar {
                ToolbarItem(placement: .cancellationAction) { Button("Cancel") { dismiss() } }
            }
        }
    }

    private var consequence: LocalizedStringKey {
        if !giving.isCopy {
            "Your friend is asked first. This may not be copied, so you will not have it any more."
        } else if giving.hasFolders {
            "Your friend is asked first. You keep yours, unless something in it may not be copied."
        } else {
            "Your friend is asked first. You keep yours."
        }
    }
}

/// Something that another person gave, and the question whether to take it.
struct GiftBar: View {
    let model: InventoryModel
    let gift: VWGift
    /// Gifts that are asked about after this one.
    let othersWaiting: Int

    var body: some View {
        HStack(spacing: 12) {
            Image(systemName: "gift.fill")
                .font(.title2)
                .foregroundStyle(.pink)
                .accessibilityHidden(true)
            VStack(alignment: .leading) {
                // Others chose the names, so none of it is read as markup.
                Text(verbatim: gift.name).lineLimit(1)
                Group {
                    if gift.count > 1 {
                        Text("\(gift.count) things from \(Text(verbatim: gift.giver))")
                    } else {
                        Text("From \(Text(verbatim: gift.giver))")
                    }
                }
                .font(.callout)
                .foregroundStyle(.secondary)
                .lineLimit(1)
                if othersWaiting > 0 {
                    Text("\(othersWaiting) more waiting")
                        .font(.footnote)
                        .foregroundStyle(.secondary)
                }
            }
            Spacer()
            Button("No") { model.answer(gift, takesIt: false) }
            Button("Take it") { model.answer(gift, takesIt: true) }
                .buttonStyle(.borderedProminent)
        }
        .padding(.horizontal, 24)
        .padding(.vertical, 8)
    }
}
