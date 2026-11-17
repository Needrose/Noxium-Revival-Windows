#pragma once

#include <string>

namespace config {

struct Range {
    bool enabled{};
    int min{};
    int max{};
};

struct Values {
    struct {
        bool enabled{};
        int toggle{};
        bool stabilizer{};
        bool smoothing{};
        bool allowLocalplayer{};
        bool allowLocalplayerTeam{};
        bool humanoids{};
    } esp;

    struct {
        bool enabled{};
        int toggle{};
        int trigger{};
        std::string mode{};
        std::string part{};
        bool teamcheck{};
        bool alivecheck{};
        bool humanoids{};
    } aimbot;

    struct {
        bool enabled{};
        float radius{};
        float thickness{};
    } fovcircle;

    struct {
        bool enabled{};
        int toggle{};
        bool teamcheck{};
        bool alivecheck{};
        int delay{};
        Range randomizedDelay{};
        Range randomizedReactionTime{};
        bool humanoids{};
    } triggerbot;

    struct {
        bool enabled{};
        int toggle{};
        float speed{};
        float hover{};
        int forward{};
        int left{};
        int back{};
        int right{};
        int up{};
        int down{};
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
        int toggle{};
        float speed{};
    } freecam;

    struct {
        bool enabled{};
        int toggle{};
    } infjump;

    struct {
        bool enabled{};
        float value{};
    } gravity;

    struct {
        bool enabled{};
        int toggle{};
    } noclip;
};

}
