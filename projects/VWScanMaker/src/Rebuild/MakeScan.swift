import Foundation
import RealityKit

@main
struct MakeScan {
    static let help = """
        vw_make_scan PHOTOS MODEL.glb [--height METRES] [--surroundings] [--keep FOLDER]
        Makes a model from a folder with photos of one thing: spatial photos of the glasses,
        pictures of the scan page on the phone, or any others.
          --height        size of the thing, when the photos do not tell it
          --surroundings  keep what is around the thing
          --keep          leave the single pictures and .usdz files in this new folder
        """

    static func main() async {
        do {
            try await run(Array(CommandLine.arguments.dropFirst()))
        } catch {
            FileHandle.standardError.write(Data("\(error.localizedDescription)\n".utf8))
            exit(1)
        }
    }

    private static func run(_ arguments: [String]) async throws {
        guard let options = Options(arguments) else {
            print(help)
            exit(2)
        }
        guard PhotogrammetrySession.isSupported else { throw Trouble("This Mac cannot make models from photos") }
        let files = FileManager.default
        let work = options.keep ?? files.temporaryDirectory.appending(path: "vw_scan_\(UUID().uuidString)")
        let pictures = work.appending(path: "pictures")
        try files.createDirectory(at: work, withIntermediateDirectories: false)
        defer { if options.keep == nil { try? files.removeItem(at: work) } }
        try files.createDirectory(at: pictures, withIntermediateDirectories: false)

        let job = VWScanJob(photos: options.photos, pictures: pictures)
        for name in job.unreadable { print("Cannot read \(name)") }
        print("\(job.pictureCount) pictures, \(job.stereoCount) spatial photos")

        let start = Date()
        let rebuild = Rebuild(pictures: pictures, work: work, keepsSurroundings: options.surroundings)
        let outcome = try await rebuild.run { _ in }
        for remark in outcome.remarks { print(remark) }
        for place in outcome.places { job.setPosition(place.position, turn: place.turn, ofPicture: place.name) }
        print("Places of \(outcome.places.count) pictures found, \(Int(-start.timeIntervalSinceNow)) s")
        try job.write(outcome.models, to: options.model, height: options.height)
        print(job.report)
    }
}

struct Trouble: LocalizedError {
    let errorDescription: String?
    init(_ words: String) { errorDescription = words }
}
