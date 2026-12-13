import Foundation
import RealityKit

/// Lets Object Capture make one model at several levels of detail, and find the cameras.
struct Rebuild {
    /// Triangles of the level for far away. Apple limits the two finer ones to 50,000 and 25,000.
    private static let farTriangles: UInt = 4_000

    let pictures: URL
    let work: URL
    let keepsSurroundings: Bool

    struct Place {
        let name: String
        let position: SIMD3<Float>
        let turn: simd_quatf
    }

    struct Outcome {
        var places: [Place] = []
        /// The finest first.
        let models: [URL]
        var remarks: [String] = []
    }

    func run(progress: (Double) -> Void) async throws -> Outcome {
        var configuration = PhotogrammetrySession.Configuration()
        configuration.isObjectMaskingEnabled = !keepsSurroundings
        configuration.customDetailSpecification.maximumPolygonCount = Self.farTriangles
        configuration.customDetailSpecification.maximumTextureDimension = .oneK
        configuration.customDetailSpecification.outputTextureMaps = [.diffuseColor, .normal]

        let names = ["near", "middle", "far"].map { work.appending(path: "\($0).usdz") }
        let requests: [PhotogrammetrySession.Request] = [
            .poses, .modelFile(url: names[0], detail: .reduced), .modelFile(url: names[1], detail: .preview),
            .modelFile(url: names[2], detail: .custom),
        ]
        let session = try PhotogrammetrySession(input: pictures, configuration: configuration)
        try session.process(requests: requests)

        var outcome = Outcome(models: names)
        for try await output in session.outputs {
            switch output {
            case .requestComplete(_, .poses(let poses)):
                outcome.places = poses.posesBySample.compactMap { sample, pose in
                    poses.urlsBySample[sample].map {
                        Place(name: $0.lastPathComponent, position: pose.translation, turn: pose.rotation)
                    }
                }
            case .requestProgress(_, let share): progress(share)
            case .requestError(_, let error): throw error
            case .invalidSample(let sample, let reason): outcome.remarks.append("Picture \(sample): \(reason)")
            case .skippedSample(let sample): outcome.remarks.append("Picture \(sample) did not fit the others")
            case .stitchingIncomplete: outcome.remarks.append("Some pictures could not be joined to the rest")
            case .processingComplete: return outcome
            case .processingCancelled: throw CancellationError()
            default: break
            }
        }
        return outcome
    }
}
