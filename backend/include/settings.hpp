#pragma once

#include <string>
#include <vector>

namespace config {

struct Range {
    bool enabled{};
    int min{};
    int max{};
};

struct Values {
    struct {
        bool enabled{};
        std::vector<int> toggle;
        bool stabilizer{};
        bool smoothing{};
        bool allowLocalplayer{};
        bool allowLocalplayerTeam{};
        bool humanoids{};
    } esp;

    struct {
        bool enabled{};
        std::vector<int> toggle;
        std::vector<int> trigger;
        std::string mode{};
        std::string part{};
        std::string closestTo{};
        bool teamcheck{};
        bool alivecheck{};
        bool wallcheck{};
        bool humanoids{};
    } aimbot;

    struct {
        bool enabled{};
        float radius{};
        float thickness{};
    } fovcircle;

    struct {
        bool enabled{};
        std::vector<int> toggle;
        bool teamcheck{};
        bool alivecheck{};
        int delay{};
        Range randomizedDelay{};
        Range randomizedReactionTime{};
        bool humanoids{};
    } triggerbot;

    struct {
        bool enabled{};
        std::vector<int> toggle;
        float speed{};
        float hover{};
        std::vector<int> forward, left, back, right, up, down;
    } fly;

    struct {
        bool enabled{};
        float speed{};
    } walkspeed;

    struct {
        bool enabled{};
        float value{};
    } jumppower;

    struct {
        bool enabled{};
        float value{};
    } jumpheight;

    struct {
        bool enabled{};
        bool value{};
    } usejumppower;

    struct {
        bool enabled{};
        float speed{};
    } velocityspeed;

    struct {
        bool enabled{};
        std::vector<int> toggle;
        float speed{};
    } freecam;

    struct {
        bool enabled{};
        std::vector<int> toggle;
    } infjump;

    struct {
        bool enabled{};
        std::vector<int> toggle;
        std::vector<int> trigger;
    } clicktp;

    struct {
        bool enabled{};
        float size{};
        bool humanoids{};
        bool allowLocalplayer{};
        bool allowLocalplayerTeam{};
    } hitboxexpander;

    struct {
        bool enabled{};
        float value{};
    } gravity;

    struct {
        bool enabled{};
        std::vector<int> toggle;
    } noclip;
};

}
