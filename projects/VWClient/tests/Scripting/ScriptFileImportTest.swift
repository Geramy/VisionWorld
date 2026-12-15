import Foundation

@main
enum ScriptFileImportTest {
    static func main() throws {
        // Valid UTF-8 with BOM and CRLF normalizes cleanly.
        let valid = Data("\u{FEFF}--!strict\r\nobject:setPhysical(true)\r\n".utf8)
        let decoded = try ScriptFileImport.decode(valid)
        precondition(decoded == "--!strict\nobject:setPhysical(true)\n")

        // Empty and whitespace-only files are rejected.
        expectError(.empty) { _ = try ScriptFileImport.decode(Data()) }
        expectError(.empty) { _ = try ScriptFileImport.decode(Data("   \r\n\t ".utf8)) }

        // Oversized files are rejected at maxBytes + 1 without loading arbitrary data.
        let over = Data(repeating: UInt8(ascii: "a"), count: ScriptFileImport.maxBytes + 1)
        expectError(.tooLarge(limit: ScriptFileImport.maxBytes)) {
            _ = try ScriptFileImport.decode(over)
        }

        // Binary / invalid UTF-8 files are rejected.
        expectError(.invalidUtf8) { _ = try ScriptFileImport.decode(Data([0x61, 0x00, 0x62])) }
        expectError(.invalidUtf8) { _ = try ScriptFileImport.decode(Data([0xFF, 0xFE, 0xFD])) }

        // File-on-disk round-trip with `.luau` extension works end to end.
        let dir = FileManager.default.temporaryDirectory
            .appendingPathComponent("vw-script-import-\(UUID().uuidString)", isDirectory: true)
        try FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true)
        defer { try? FileManager.default.removeItem(at: dir) }

        let scriptUrl = dir.appendingPathComponent("helicopter.luau")
        try "--!strict\nprint('ok')\n".write(to: scriptUrl, atomically: true, encoding: .utf8)
        let loaded = try ScriptFileImport.load(url: scriptUrl)
        precondition(loaded == "--!strict\nprint('ok')\n")

        let hugeUrl = dir.appendingPathComponent("huge.luau")
        try Data(repeating: UInt8(ascii: "x"), count: ScriptFileImport.maxBytes + 4096)
            .write(to: hugeUrl)
        expectError(.tooLarge(limit: ScriptFileImport.maxBytes)) {
            _ = try ScriptFileImport.load(url: hugeUrl)
        }

        // Allowed types include .luau and plain text.
        precondition(!ScriptFileImport.allowedTypes.isEmpty)
        precondition(ScriptFileImport.allowedTypes.contains(.plainText))
    }

    private static func expectError(_ expected: ScriptFileImportError, _ body: () throws -> Void) {
        do {
            try body()
            fatalError("Expected \(expected) but call succeeded")
        } catch let actual as ScriptFileImportError {
            precondition(actual == expected, "Expected \(expected), got \(actual)")
        } catch {
            fatalError("Unexpected error: \(error)")
        }
    }
}
