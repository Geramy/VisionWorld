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
        ("What’s that player’s name?", [:], "identify nearby players"),
        ("What’s the closest object to me?", ["nearestObject": "A bench is closest."], "bench"),
        ("Can you tell what it’s used for?", ["nearestObject": "A cone is closest."], "can’t verify what that object is used for")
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
            precondition(!spoken.contains("Harbor Lantern") && spoken.contains("world shares"))
        }
        if question.contains("reach it") { precondition(!spoken.contains("north")) }
        precondition((snapshot.isEmpty ? engine.worldReads == reads : engine.worldReads > reads), question)
        precondition(snapshot.isEmpty && !question.contains("player’s name") ? Lemonade.exchanges.count > exchanges : Lemonade.exchanges.count == exchanges, question)
    }
    session.end()
}
