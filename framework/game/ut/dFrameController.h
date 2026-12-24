#pragma once

#include "types.h"

namespace ut {
// The frame counter of an animation: a frame range, a speed and a play mode (once, loop, ping-pong, forwards or
// backwards).
class FrameController
{
public:
    // the values of m_PlayMode
    enum PlayMode
    {
        PLAY_MODE_ONCE,          // from the start to the end frame, then it ends
        PLAY_MODE_ONCE_REVERSE,  // from the end to the start frame, then it ends
        PLAY_MODE_LOOP,
        PLAY_MODE_LOOP_REVERSE,
        PLAY_MODE_PING_PONG,     // forwards and backwards in turn
        PLAY_MODE_NUM
    };
    // the values of m_State
    enum State
    {
        STATE_STOPPED,
        STATE_PLAYING,
        STATE_STOPPING,  // stopped this frame (the frame is still applied once; then STATE_STOPPED)
        STATE_3          // also becomes STATE_STOPPED (not set in the binary)
    };
    FrameController()
        : m_EndFrame(1.0f), m_StartFrame(0.0f), m_Frame(0.0f), m_Speed(1.0f), m_State(STATE_STOPPED), m_PlayMode(PLAY_MODE_ONCE),
          m_IsEnd(false), m_IsReverse(false), m_IsStopRequested(false)
    {
    }
    virtual ~FrameController() {}

    // the frame goes back to where the play mode starts
    virtual void Reset();
    // the frame is applied; true: the animation was applied
    virtual bool Calc() = 0; // slot 0x0C
    // the animation is played again from the start
    virtual void Restart() = 0; // slot 0x10
    virtual void Play() = 0; // slot 0x14
    virtual void Stop() = 0; // slot 0x18
    virtual void SetEndFrame(f32 frame);
    virtual void SetStartFrame(f32 frame);
    virtual void SetSpeed(f32 speed);
    virtual void SetPlayMode(s32 mode);
    virtual void SetFrame(f32 frame);

    f32 m_EndFrame;          // 0x04
    f32 m_StartFrame;        // 0x08
    f32 m_Frame;             // 0x0C
    f32 m_Speed;             // 0x10
    s32 m_State;             // 0x14 State
    s32 m_PlayMode;          // 0x18 PlayMode
    bool m_IsEnd;            // 0x1C the end of a one-time animation was reached
    bool m_IsReverse;        // 0x1D ping-pong: on the way back
    bool m_IsStopRequested;  // 0x1E (not set in the binary)
};
ASSERT_SIZE(FrameController, 0x20);
} // namespace ut
