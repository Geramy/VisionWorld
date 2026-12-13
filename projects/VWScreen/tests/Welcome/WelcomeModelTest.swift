import Foundation

/// Fails with a line for each expectation that does not hold.
@main @MainActor
struct WelcomeModelTest {
    static var failures = 0

    static func main() {
        closesOnEveryStepAndStaysClosed()
        closesWhenSomebodyCameBackForOneStep()
        comesBackWhenAsked()
        leadsThroughAllSteps()
        UserDefaults.standard.removeObject(forKey: WelcomeModel.wasWelcomed)
        exit(failures == 0 ? 0 : 1)
    }

    static func closesOnEveryStepAndStaysClosed() {
        for count in 0..<WelcomeModel.Step.allCases.count {
            let model = newcomer()
            expect(model.isOpen, "a newcomer is welcomed")
            for _ in 0..<count { model.next() }
            expect(model.step == WelcomeModel.Step.allCases[count], "step \(count) is shown")
            model.close()
            expect(!model.isOpen, "step \(count) closes")
            expect(!WelcomeModel().isOpen, "it does not come back by itself after step \(count)")
        }
    }

    static func closesWhenSomebodyCameBackForOneStep() {
        let model = newcomer()
        model.close()
        model.open(at: .look)
        expect(model.isOpen && !model.leadsIn, "only that step, and not into the world")
        model.close()
        expect(!model.isOpen, "it closes")
    }

    static func comesBackWhenAsked() {
        let model = newcomer()
        model.next()
        model.close()
        model.open()
        expect(model.isFirst && model.leadsIn, "it begins again at the first step")
    }

    static func leadsThroughAllSteps() {
        let model = newcomer()
        model.back()
        expect(model.isFirst, "nothing is before the first step")
        while !model.isLast { model.next() }
        model.next()
        expect(!model.isOpen, "it closes after the last step")
        expect(!WelcomeModel().isOpen, "and counts as seen")
    }

    private static func newcomer() -> WelcomeModel {
        UserDefaults.standard.removeObject(forKey: WelcomeModel.wasWelcomed)
        return WelcomeModel()
    }

    private static func expect(_ isTrue: Bool, _ what: String, line: Int = #line) {
        if !isTrue {
            failures += 1
            print("WelcomeModelTest.swift:\(line): \(what)")
        }
    }
}
