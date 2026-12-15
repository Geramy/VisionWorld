#pragma once

#include <VWShared/Packets/Chat/VWChatAnswerPacket.hpp>
#include <VWShared/Packets/Chat/VWChatLostPacket.hpp>
#include <VWShared/Packets/Chat/VWChatMessagePacket.hpp>
#include <VWShared/Packets/Chat/VWChatReadPacket.hpp>
#include <VWShared/Packets/Chat/VWChatReportPacket.hpp>
#include <VWShared/Packets/Chat/VWChatSendPacket.hpp>
#include <VWShared/Packets/Core/PacketDispatcher.hpp>
#include <VWShared/Packets/Files/VWFileAnswerPacket.hpp>
#include <VWShared/Packets/Files/VWFileOfferPacket.hpp>
#include <VWShared/Packets/Files/VWFilePiecePacket.hpp>
#include <VWShared/Packets/Files/VWFileQuestionPacket.hpp>
#include <VWShared/Packets/Friends/VWFriendPresencePacket.hpp>
#include <VWShared/Packets/Friends/VWFriendRequestPacket.hpp>
#include <VWShared/Packets/Friends/VWFriendsPacket.hpp>
#include <VWShared/Packets/Groups/VWGroupRequestPacket.hpp>
#include <VWShared/Packets/Groups/VWOwnGroupsPacket.hpp>
#include <VWShared/Packets/Inventory/VWGiftsPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryContentPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryLookPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryPagePacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryReadPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryRequestPacket.hpp>
#include <VWShared/Packets/Land/VWCityPacket.hpp>
#include <VWShared/Packets/Land/VWCityUsesPacket.hpp>
#include <VWShared/Packets/Land/VWCityUsesQuestionPacket.hpp>
#include <VWShared/Packets/Land/VWEntryRefusedPacket.hpp>
#include <VWShared/Packets/Land/VWLandAccessPacket.hpp>
#include <VWShared/Packets/Land/VWLandAccessQuestionPacket.hpp>
#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>
#include <VWShared/Packets/Land/VWLandFactsPacket.hpp>
#include <VWShared/Packets/Land/VWLandQuestionPacket.hpp>
#include <VWShared/Packets/Land/VWLandRequestPacket.hpp>
#include <VWShared/Packets/Land/VWLandRightsPacket.hpp>
#include <VWShared/Packets/Land/VWOwnLandPacket.hpp>
#include <VWShared/Packets/Looks/VWLookRequestPacket.hpp>
#include <VWShared/Packets/Looks/VWPlayerLookPacket.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>
#include <VWShared/Packets/Movement/VWMovePacket.hpp>
#include <VWShared/Packets/Movement/VWSecondJumpMovePacket.hpp>
#include <VWShared/Packets/Movement/VWPosePacket.hpp>
#include <VWShared/Packets/Movement/VWPosesPacket.hpp>
#include <VWShared/Packets/Movement/VWTravelAnswerPacket.hpp>
#include <VWShared/Packets/Movement/VWTravelRequestPacket.hpp>
#include <VWShared/Packets/Neighbours/VWNeighboursPacket.hpp>
#include <VWShared/Packets/Neighbours/VWPassOnPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseHandsPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseMovesPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseNewsPacket.hpp>
#include <VWShared/Packets/Objects/VWScriptRequestPacket.hpp>
#include <VWShared/Packets/Objects/VWScriptStatePacket.hpp>
#include <VWShared/Packets/Objects/VWThingAnimPacket.hpp>
#include <VWShared/Packets/Objects/VWThingClickPacket.hpp>
#include <VWShared/Packets/Objects/VWThingRequestPacket.hpp>
#include <VWShared/Packets/Objects/VWThingsPacket.hpp>
#include <VWShared/Packets/Session/VWCompanionRequestPacket.hpp>
#include <VWShared/Packets/Session/VWHelloPacket.hpp>
#include <VWShared/Packets/Session/VWLeavePacket.hpp>
#include <VWShared/Packets/Session/VWOtherDevicePacket.hpp>
#include <VWShared/Packets/Session/VWPersonProofPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerJoinedPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerLeftPacket.hpp>
#include <VWShared/Packets/Session/VWSuspendedPacket.hpp>
#include <VWShared/Packets/Session/VWVersionRefusedPacket.hpp>
#include <VWShared/Packets/Session/VWWelcomePacket.hpp>
#include <VWShared/Packets/Terrain/VWLandOverviewPacket.hpp>
#include <VWShared/Packets/Terrain/VWLandOverviewRequestPacket.hpp>
#include <VWShared/Packets/Terrain/VWTerrainChunkPacket.hpp>
#include <VWShared/Packets/Terrain/VWTerrainGonePacket.hpp>
#include <VWShared/Packets/Voice/VWVoicePacket.hpp>
#include <VWShared/Packets/Voice/VWVoiceStatePacket.hpp>
#include <VWShared/Packets/Weather/VWCloudWeatherPacket.hpp>

namespace vw::packets {

/// What the server accepts from a headset.
using ServerDispatcher = PacketDispatcher<VWPersonProofPacket, VWHelloPacket, VWLeavePacket,
                                          VWCompanionRequestPacket, VWMovePacket, VWSecondJumpMovePacket,
                                          VWPosePacket, VWTravelRequestPacket,
                                          VWLandOverviewRequestPacket,
                                          VWLandRequestPacket, VWGroupRequestPacket,
                                          VWLandQuestionPacket, VWLandAccessQuestionPacket,
                                          VWCityUsesQuestionPacket, VWThingRequestPacket,
                                          VWScriptRequestPacket, VWThingClickPacket,
                                          VWLooseGripPacket, VWLooseHandsPacket,
                                          VWFriendRequestPacket, VWChatSendPacket,
                                          VWChatReadPacket, VWChatReportPacket,
                                          VWLookRequestPacket,
                                          VWInventoryRequestPacket, VWInventoryLookPacket,
                                          VWInventoryReadPacket,
                                          VWFileOfferPacket, VWFilePiecePacket, VWFileQuestionPacket,
                                          VWVoiceStatePacket, VWPassOnPacket>;

/// What a headset accepts from the server.
using ClientDispatcher = PacketDispatcher<VWWelcomePacket, VWVersionRefusedPacket,
                                          VWSuspendedPacket, VWOtherDevicePacket,
                                          VWPlayerJoinedPacket, VWPlayerLeftPacket,
                                          VWAvatarsPacket, VWPosesPacket, VWTerrainChunkPacket, VWTerrainGonePacket,
                                          VWLandOverviewPacket, VWCloudWeatherPacket, VWTravelAnswerPacket,
                                          VWLandAnswerPacket, VWOwnLandPacket, VWCityPacket,
                                          VWLandRightsPacket, VWEntryRefusedPacket,
                                          VWLandFactsPacket, VWLandAccessPacket, VWCityUsesPacket,
                                          VWOwnGroupsPacket, VWThingsPacket,
                                          VWScriptStatePacket, VWThingAnimPacket,
                                          VWLooseNewsPacket, VWLooseMovesPacket,
                                          VWFriendsPacket, VWFriendPresencePacket,
                                          VWChatAnswerPacket, VWChatMessagePacket,
                                          VWChatLostPacket,
                                          VWPlayerLookPacket,
                                          VWInventoryPagePacket, VWInventoryContentPacket,
                                          VWGiftsPacket,
                                          VWFileAnswerPacket, VWFilePiecePacket,
                                          VWNeighboursPacket, VWPassOnPacket>;

/// What a headset accepts straight from another one; see IPeerLink.
using PeerDispatcher = PacketDispatcher<VWPosePacket, VWVoicePacket>;

}  // namespace vw::packets
