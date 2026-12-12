import SwiftUI

extension View {
    /// Says why the server did not do what the player wanted of friends and groups. Looks
    /// each time that `moment` changes.
    func tellProblems(of friends: VWFriends, at moment: Date) -> some View {
        modifier(FriendProblems(friends: friends, moment: moment))
    }
}

private struct FriendProblems: ViewModifier {
    let friends: VWFriends
    let moment: Date
    @State private var problem: String?

    func body(content: Content) -> some View {
        content
            .onChange(of: moment) { problem = friends.takeProblem() ?? problem }
            .alert(
                "That did not work", isPresented: Binding { problem != nil } set: { _ in problem = nil }
            ) {
                Button("OK") { problem = nil }
            } message: {
                Text(LocalizedStringKey(problem ?? ""))
            }
    }
}
