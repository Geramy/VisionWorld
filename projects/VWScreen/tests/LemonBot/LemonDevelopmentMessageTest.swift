#if VW_DEVELOPMENT
import Foundation

@main
enum LemonDevelopmentMessageTest {
    static func main() throws {
        let folder = FileManager.default.temporaryDirectory.appending(path: UUID().uuidString)
        defer { try? FileManager.default.removeItem(at: folder) }
        var pane = LemonDevelopmentMessage(directory: folder)
        let file = folder.appending(path: "message.txt")
        precondition(pane.update(ownBot: false, dismiss: false) == nil)
        try Data("Check the north gate.".utf8).write(to: file)
        precondition(pane.update(ownBot: false, dismiss: false) == nil)
        precondition(pane.update(ownBot: true, dismiss: false) == "Check the north gate.")
        precondition(pane.update(ownBot: true, dismiss: true) == nil)
        precondition(pane.update(ownBot: true, dismiss: false) == nil)
        try Data("Now check the well.".utf8).write(to: file, options: .atomic)
        precondition(pane.update(ownBot: true, dismiss: false) == "Now check the well.")
        try Data(repeating: 65, count: 8192).write(to: file)
        precondition(pane.update(ownBot: true, dismiss: false) == nil)
        try Data([0xff]).write(to: file)
        precondition(pane.update(ownBot: true, dismiss: false) == nil)
    }
}
#endif
