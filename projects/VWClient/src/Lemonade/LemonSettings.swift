import SwiftUI

extension MenuPage {
    static let intelligence = MenuPage(
        "intelligence", title: "Artificial Intelligence", symbol: "brain", isListed: false
    ) { LemonSettings() }
}

private struct LemonSettings: View {
    @Environment(Entrance.self) private var entrance
    private var signedIn: Bool { entrance.engine.isConnected && !entrance.engine.friends.isGuest }
    @AppStorage("LemonMachine") private var saved = ""
    @AppStorage("LemonChat") private var chat = ""
    @AppStorage("LemonSpeechVoice") private var voice = "af_heart"
    #if os(visionOS)
    @AppStorage(LemonTranscriptionMode.key) private var transcription = LemonTranscriptionMode.onThisDevice
    #endif
    @State private var kokoro = false
    @State private var typed = ""
    @State private var nearby = [LemonMachine]()
    @State private var peers = [LemonMachine]()
    @State private var code = ""
    @State private var busy = false
    @State private var soon = false
    @State private var checking = false
    @State private var models = [String]()
    @State private var status = ""
    @State private var scan = UUID()
    @State private var refresh = UUID()

    var body: some View {
        Form {
            Section("Provider") {
                Label("Lemonade", systemImage: "checkmark")
                Button("OpenAI Compatibility") { soon = true }
                    .alert("Coming soon", isPresented: $soon) { Button("OK") {} }
            }
            Section {
                Button("Invite a Lemonade machine") {
                    busy = true
                    Task {
                        let invite = await LemonNetwork.shared.invite()
                        busy = false
                        code = invite ?? "Could not create an invitation."
                        guard let invite else { return }
                        try? await Task.sleep(for: .seconds(600))
                        if code == invite { code = "" }
                    }
                }.disabled(!signedIn || busy)
                if !code.isEmpty { Text(code).monospacedDigit().privacySensitive() }
                Button("Find my mesh devices") {
                    busy = true
                    Task {
                        let result = await LemonNetwork.shared.machines()
                        peers = result ?? []
                        busy = false
                        code = result == nil ? "Mesh unavailable." : peers.isEmpty ? "No machines found." : ""
                    }
                }.disabled(!signedIn || busy)
                machines(peers)
            } header: {
                Text("My account")
            } footer: {
                Text(signedIn
                     ? "Enter the code in Lemonade under Account → Enable Mesh or Join another network within ten minutes. Then find your devices."
                     : "Join the world with your account to invite a machine.")
            }
            Section {
                Button("Search nearby") { scan = UUID() }
                machines(nearby)
                TextField("Server address", text: $typed, prompt: Text("http://machine.local:13305"))
                    .labelsHidden()
                    .autocorrectionDisabled()
                Button("Use this address") {
                    if let url = Lemonade.origin(typed) { choose(url) }
                }.disabled(Lemonade.origin(typed) == nil)
            } header: {
                Text("Local network")
            } footer: {
                Text("Only choose a machine you trust. It receives your messages and receives your audio if you use Lemonade Whisper. HTTP on the local network is unencrypted.")
            }
            #if os(visionOS)
            Section {
                Picker("Speech recognition", selection: $transcription) {
                    Text("On This Device").tag(LemonTranscriptionMode.onThisDevice)
                    Text("Lemonade Whisper").tag(LemonTranscriptionMode.lemonadeWhisper)
                }
            } footer: {
                Text("On This Device keeps microphone audio on your headset. Choose Lemonade Whisper to send it to your selected machine for transcription. Changing this setting ends the conversation.")
            }
            #endif
            if !saved.isEmpty {
                Section("Chat model") {
                    Text(verbatim: saved)
                    if !chat.isEmpty { Text("Selected: \(chat)") }
                    if checking { ProgressView() }
                    if !status.isEmpty { Text(status) }
                    ForEach(models, id: \.self) { model in
                        Button { chat = model; status = "" } label: {
                            Label(model, systemImage: chat == model ? "checkmark" : "circle")
                        }
                    }
                    Button("Check again") { refresh = UUID() }
                }
                Section("Lemon Bot voice") {
                    Picker("Voice", selection: $voice) {
                        Text("Heart (American)").tag("af_heart").disabled(!kokoro)
                        Text("Bella (American)").tag("af_bella").disabled(!kokoro)
                        Text("Emma (British)").tag("bf_emma").disabled(!kokoro)
                        Text("System Voice").tag("system")
                    }
                    if !checking && !kokoro {
                        Text("Kokoro is unavailable on this machine. Install Kokoro in Lemonade or choose System Voice.")
                    }
                }
            }
        }
        .task(id: scan) { nearby = (try? await LemonMachine.nearby()) ?? [] }
        .task(id: refresh) { await checkModels() }
    }

    private func machines(_ entries: [LemonMachine]) -> some View {
        ForEach(entries) { machine in
            Button { choose(machine.id) } label: {
                VStack(alignment: .leading) {
                    Text(verbatim: machine.name)
                    Text(verbatim: machine.id.absoluteString).font(.caption)
                }
            }
        }
    }

    private func choose(_ url: URL) {
        if saved != url.absoluteString {
            chat = ""
            saved = url.absoluteString
            models = []
        }
        refresh = UUID()
    }

    private func checkModels() async {
        guard !saved.isEmpty, let server = URL(string: saved) else { return }
        checking = true
        status = ""
        models = []
        kokoro = false
        do {
            let data = try await Lemonade.request(server.appending(path: "v1/models"))
            guard !Task.isCancelled, saved == server.absoluteString else { return }
            models = try Lemonade.chatModels(data)
            kokoro = try Lemonade.supportsKokoro(data)
            UserDefaults.standard.set(try Lemonade.inferenceModels(data), forKey: "LemonInferenceModels")
            UserDefaults.standard.set(server.absoluteString, forKey: "LemonInferenceMachine")
            if models.isEmpty { status = "No chat models available." }
            else if !chat.isEmpty && !models.contains(chat) { status = "Selected model unavailable." }
        } catch {
            guard !Task.isCancelled, saved == server.absoluteString else { return }
            UserDefaults.standard.removeObject(forKey: "LemonInferenceModels")
            UserDefaults.standard.removeObject(forKey: "LemonInferenceMachine")
            status = "Machine unavailable."
        }
        checking = false
    }
}
