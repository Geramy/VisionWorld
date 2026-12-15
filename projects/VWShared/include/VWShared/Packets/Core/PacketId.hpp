#pragma once

#include <cstdint>

namespace vw::packets {

/// First byte of every frame. Each category has its own range, listed in
/// docs/Packets.md. Values are part of the protocol: never reuse or renumber one.
enum class PacketId : std::uint8_t {
    // Session
    Hello = 0x01,
    Welcome = 0x02,
    Leave = 0x03,
    PlayerJoined = 0x04,
    PlayerLeft = 0x05,
    PersonProof = 0x06,
    VersionRefused = 0x07,
    Suspended = 0x08,
    OtherDevice = 0x09,
    CompanionRequest = 0x0A,

    // Movement
    Move = 0x10,
    Avatars = 0x11,
    TravelRequest = 0x12,
    TravelAnswer = 0x13,
    Pose = 0x14,
    Poses = 0x15,
    SecondJumpMove = 0x16,

    // Chat
    ChatSend = 0x20,
    ChatAnswer = 0x21,
    ChatMessage = 0x22,
    ChatRead = 0x23,
    ChatLost = 0x24,
    ChatReport = 0x25,

    // Voice
    Voice = 0x30,
    VoiceState = 0x31,

    // Friends
    FriendRequest = 0x40,
    Friends = 0x41,
    FriendPresence = 0x42,

    // Groups
    GroupRequest = 0x50,
    OwnGroups = 0x51,

    // Land
    LandRequest = 0x70,
    LandAnswer = 0x71,
    OwnLand = 0x72,
    City = 0x73,
    LandRights = 0x74,
    EntryRefused = 0x75,
    LandQuestion = 0x76,
    LandFacts = 0x77,
    LandAccessQuestion = 0x78,
    LandAccess = 0x79,
    CityUsesQuestion = 0x7A,
    CityUses = 0x7B,

    // Objects
    ThingRequest = 0x80,
    Things = 0x81,
    ScriptRequest = 0x88,
    ScriptState = 0x89,
    ThingClick = 0x8A,
    ThingAnim = 0x8B,
    LooseGrip = 0x90,
    LooseHands = 0x91,
    LooseMoves = 0x92,
    LooseNews = 0x93,

    // Terrain
    TerrainChunk = 0xA0,
    TerrainGone = 0xA1,
    LandOverviewRequest = 0xA2,
    LandOverview = 0xA3,

    // Weather
    CloudWeather = 0xA8,

    // Inventory
    InventoryRequest = 0xB0,
    InventoryLook = 0xB1,
    InventoryRead = 0xB2,
    InventoryPage = 0xB3,
    InventoryContent = 0xB4,
    Gifts = 0xB5,

    // Transport
    UdpTicket = 0xC0,
    KeepAlive = 0xC1,
    WorldQuestion = 0xC2,
    WorldProof = 0xC3,

    // Looks
    LookRequest = 0xD0,
    PlayerLook = 0xD1,

    // Neighbours
    Neighbours = 0xD8,
    PassOn = 0xD9,
    Introductions = 0xDA,

    // Files
    FileOffer = 0xE0,
    FileAnswer = 0xE1,
    FileQuestion = 0xE2,
    FilePiece = 0xE3,
};

}  // namespace vw::packets
