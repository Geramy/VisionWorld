#include <VWLand/Office/RegionCommands.hpp>

#include <utility>

namespace vw::land {

LandOwner RegionCommands::party(AreaId area) const {
    return base_.acting_for(rules_.speaker_for(area));
}

RegionCommands::Result RegionCommands::done(Outcome<Changes<Region>> outcome, AreaId about) const {
    if (!outcome) {
        return outcome.refusal();
    }
    LandChanges changes;
    changes.regions = std::move(*outcome);
    return base_.logged(std::move(changes), Deed::RegionChanged, about);
}

RegionCommands::Result RegionCommands::found(AreaId member, const std::string& name) const {
    return done(rules_.found(party(member), member, name), member);
}

RegionCommands::Result RegionCommands::invite(AreaId region,
                                              const std::vector<AreaId>& members) const {
    return done(rules_.invite(party(region), region, members), region);
}

RegionCommands::Result RegionCommands::accept(AreaId region, AreaId member) const {
    return done(rules_.accept(party(member), region, member), member);
}

RegionCommands::Result RegionCommands::leave(AreaId member) const {
    return done(rules_.leave(party(member), member), member);
}

RegionCommands::Result RegionCommands::split(AreaId member, const std::vector<AreaId>& others,
                                             const std::string& name) const {
    return done(rules_.split(party(member), member, others, name), member);
}

RegionCommands::Result RegionCommands::merge(AreaId region, AreaId from) const {
    return done(rules_.merge(party(region), region, from), region);
}

}  // namespace vw::land
