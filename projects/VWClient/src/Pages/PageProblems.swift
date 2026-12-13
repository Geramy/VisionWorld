import SwiftUI

extension View {
    /// Says why the server did not do what the player wanted of friends and groups. Looks
    /// each time that `moment` changes.
    func tellProblems(of friends: VWFriends, at moment: Date) -> some View {
        tellProblems(at: moment, take: friends.takeProblem)
    }

    /// The same for whatever `take` gives.
    func tellProblems(at moment: Date, take: @escaping () -> String?) -> some View {
        modifier(PageProblems(moment: moment, take: take))
    }
}

private struct PageProblems: ViewModifier {
    let moment: Date
    let take: () -> String?
    @State private var problem: String?

    func body(content: Content) -> some View {
        content
            .onChange(of: moment) { problem = take() ?? problem }
            .alert(
                "That did not work", isPresented: Binding { problem != nil } set: { _ in problem = nil }
            ) {
                Button("OK") { problem = nil }
            } message: {
                Text(LocalizedStringKey(problem ?? ""))
            }
    }
}
