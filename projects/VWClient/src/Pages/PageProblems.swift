import SwiftUI

extension View {
    /// Says why the server did not do what the player wanted, and what became of a report. Looks
    /// each time that `moment` changes.
    func tellProblems(of engine: VWWorldEngine, at moment: Date) -> some View {
        tellProblems(at: moment, take: engine.friends.takeProblem, takeThanks: engine.chat.takeReportAnswer)
    }

    /// The same for whatever `take` and `takeThanks` give.
    func tellProblems(
        at moment: Date, take: @escaping () -> String?, takeThanks: @escaping () -> String? = { nil }
    ) -> some View {
        modifier(PageProblems(moment: moment, take: take, takeThanks: takeThanks))
    }
}

private struct PageProblems: ViewModifier {
    let moment: Date
    let take: () -> String?
    let takeThanks: () -> String?
    @State private var problem: String?
    @State private var thanks: String?

    func body(content: Content) -> some View {
        content
            .onChange(of: moment) {
                problem = take() ?? problem
                thanks = takeThanks() ?? thanks
            }
            .alert(
                "That did not work", isPresented: Binding { problem != nil } set: { _ in problem = nil }
            ) {
                Button("OK") { problem = nil }
            } message: {
                Text(LocalizedStringKey(problem ?? ""))
            }
            .alert(
                "Your report", isPresented: Binding { thanks != nil } set: { _ in thanks = nil }
            ) {
                Button("OK") { thanks = nil }
            } message: {
                Text(LocalizedStringKey(thanks ?? ""))
            }
    }
}
