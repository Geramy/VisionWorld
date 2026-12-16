import Foundation

@MainActor
func exerciseSceneReplies(_ engine: VWWorldEngine) async throws {
    Lemonade.onTranscribe = nil
    Lemonade.onSpeech = nil
    LemonVoice.whenStarted = nil
    let session = LemonConversation(engine: engine, bot: 8)
    let initialReplies = LemonVoice.words.count
    Lemonade.testReply = "That is a good treehouse name."
    let turns = [
        ("What can you see?", ["surroundings": "There is dry land here."], "There is dry land here."),
        ("And now?", ["surroundings": "Water covers the ground here."], "Water covers the ground here."),
        ("What else?", ["location": "Facing east here.", "players": "The game reports three players nearby."], "Facing east"),
        ("How many people can you see?", ["players": "The game reports zero players nearby."], "zero players"),
        ("And now?", ["players": "The game reports two players nearby."], "two players"),
        ("Suggest a treehouse name", [:], "That is a good treehouse name."),
        ("What else?", [:], "That is a good treehouse name."),
        ("Find Harbor Lantern", ["places": "Harbor Lantern is nearby.", "matchedPlace": "Harbor Lantern"], "Harbor Lantern"),
        ("What are other nearby towns, and how did you find them?", ["nearbyPlaces": "Harbor Lantern\nPine Reach", "matchedPlace": "Harbor Lantern"], "Pine Reach"),
        ("I want to explore velvet moon", ["places": "I couldn’t find a nearby place with that name."], "couldn’t find"),
        ("How do I get to harbor lantern?", ["places": "Harbor Lantern is nearby.", "matchedPlace": "Harbor Lantern"], "verified route"),
        ("How do I reach it?", ["places": "Harbor Lantern is nearby.", "matchedPlace": "Harbor Lantern"], "verified route"),
        ("Tell a story about a moonlit town", [:], "That is a good treehouse name."),
        ("What’s that player’s name?", [:], "identify them by name"),
        ("What’s the closest object to me?", ["nearestObject": "A bench is closest."], "bench"),
        ("Can you tell what it’s used for?", ["nearestObject": "A cone is closest."], "I don’t know what it’s used for.")
    ]
    session.start(fresh: true)
    for (offset, (question, snapshot, answer)) in turns.enumerated() {
        await LemonConversationTest.wait { session.phase == .listening }
        let reads = engine.worldReads
        let exchanges = Lemonade.exchanges.count
        engine.snapshot = snapshot
        engine.voice.samples = Data(question.utf8)
        await LemonConversationTest.wait { LemonVoice.words.count > initialReplies + offset }
        let spoken = LemonVoice.words.last ?? ""
        precondition(spoken.contains(answer), question)
        if question.contains("other nearby towns") {
            precondition(!spoken.contains("Harbor Lantern") && spoken.contains("world’s town records"))
        }
        if question.contains("reach it") { precondition(!spoken.contains("north")) }
        precondition((snapshot.isEmpty ? engine.worldReads == reads : engine.worldReads > reads), question)
        precondition(snapshot.isEmpty && !question.contains("player’s name") ? Lemonade.exchanges.count > exchanges : Lemonade.exchanges.count == exchanges, question)
    }
    session.end()
    try await exerciseReferences(engine, includeIdentity: false)
    try await exerciseReferences(engine, includeIdentity: true)
}

@MainActor
func exerciseReferences(_ engine: VWWorldEngine, includeIdentity: Bool) async throws {
    let machine = Lemonade.selected!
    var messages = [["role": "system", "content": "Use verified facts."]]
    let name = "“Copper Tern”"
    var turns: [(String, [String: String], String, Bool)] = [
        ("Where am I?", ["location": "You’re in Pine Reach."], "Pine Reach", true),
        ("How many other players are nearby?", ["players": "I know of one other player."], "one other player", false)
    ]
    if includeIdentity {
        turns.append(("What's that player's name?", [:], "identify them by name", false))
    }
    turns += [
        ("What is the nearest thing?", ["nearestObject": "The closest is a bench."], "bench", false),
        ("What does it do?", ["nearestObject": "The closest is a cone."], "I don’t know what it’s used for.", false),
        ("What’s closest to me?", ["nearestObject": "The closest is a bench."], "bench", false),
        ("What’s it used for?", ["nearestObject": "The closest is a cone."], "I don’t know what it’s used for.", false),
        ("Make up a name for a floating town", [:], "Copper Tern", true),
        ("Is it real?", [:], "imagined", false),
        ("How would I get there?", ["matchedPlace": "Copper Tern"], "verified route", false),
        ("How do I get there?", [:], "don’t have a verified place", false),
        ("What name did you invent?", [:], "Copper Tern", false),
        ("Who is closest to me emotionally?", [:], "Copper Tern", true),
        ("What is closest to twenty?", [:], "Copper Tern", true)
    ]
    Lemonade.testReply = name
    for (question, snapshot, expected, usesModel) in turns {
        let exchanges = Lemonade.exchanges.count
        engine.snapshot = snapshot
        messages.append(["role": "user", "content": question])
        let answer = try await LemonWorldTurn.answer(using: machine, messages: messages, engine: engine) { true }
        precondition(answer.contains(expected), "\(question) → \(answer)")
        precondition((Lemonade.exchanges.count > exchanges) == usesModel, question)
        messages.append(["role": "assistant", "content": answer])
    }
}
