#pragma once

enum class SoundEffect
{
    PhantomShot = 0,
    SpectreShot,
    GhostShot,
    EnemyShot,
    HitMarker,
    HeadshotDink,
    KillChime,
    Reload,
    ReloadMagOut,
    ReloadMagIn,
    ReloadBolt,
    NewRecord,
    Pickup,
    PlayerHurt,
    Teleport,
    Footstep,
    Count
};

class Audio
{
public:
    static void init();
    static void shutdown();

    static void play(SoundEffect sfx, float volume = 1.0f);
    static void setMuted(bool muted) { sMuted = muted; }
    static bool isMuted() { return sMuted; }
    static void toggleMute() { sMuted = !sMuted; }

private:
    static bool sMuted;
};
