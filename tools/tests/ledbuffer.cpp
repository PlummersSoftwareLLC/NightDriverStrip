#include "ledbuffer.h"

static bool Upload(const std::shared_ptr<LEDBuffer>& buffer, uint32_t count, uint64_t micros)
{
    std::vector<uint8_t> packet(24 + count * 3, 0);
    auto writeLE = [&](size_t offset, size_t length, uint64_t value)
    {
        for (size_t i = 0; i < length; ++i)
            packet[offset + i] = static_cast<uint8_t>(value >> (8 * i));
    };
    writeLE(0, 2, 3);
    writeLE(2, 2, 1);
    writeLE(4, 4, count);
    writeLE(8, 8, 1777777777);
    writeLE(16, 8, micros);
    std::fill(packet.begin() + 24, packet.end(), 0x66);
    return buffer->UpdateFromWire(packet.data(), packet.size());
}

int main()
{
    auto gfx = std::make_shared<GFXBase>();
    LEDBufferManager queue(2, gfx);
    assert(Upload(queue.GetNewBuffer(), 4, 500000));
    assert(Upload(queue.GetNewBuffer(), 4, 750000));
    assert(queue.AgeOfOldestBuffer() == 0.25);
    assert(queue.AgeOfNewestBuffer() == 0.50);

    // Wrap the ring and overwrite a full frame with a single pixel.
    assert(Upload(queue.GetNewBuffer(), 1, 875000));
    assert(queue.Depth() == 2);
    assert(queue.AgeOfOldestBuffer() == 0.50);
    auto shortFrame = queue.PeekNewestBuffer();
    CRGBW whites[4] = {{1, 0}, {2, 0}, {0, 3}, {0, 4}};
    gfx->whites = whites;
    shortFrame->DrawBuffer();
    assert(gfx->output[0].r == 0x66 && gfx->output[3].r == 0);
    assert(whites[0].isZero() && whites[3].isZero());
    gfx->whites = nullptr;

    // The graphics object is resized in place before the queue sees it.
    gfx->count = 16;
    assert(!Upload(shortFrame, 16, 0));
    queue.Reconfigure(gfx);
    assert(queue.IsEmpty());
    for (int i = 0; i < 2; ++i)
    {
        auto frame = queue.GetNewBuffer();
        assert(Upload(frame, 16, 0));
        assert(!Upload(frame, 17, 0));
        assert(frame->Length() == 16);
        frame->DrawBuffer();
        assert(gfx->output.size() == 16 && gfx->output.back().r == 0x66);
    }

    // Same-size reconfiguration must not allocate. A failed shrink must
    // discard queued frames and leave the original allocation usable.
    failAllocation = true;
    queue.Reconfigure(gfx);
    auto frame = queue.GetNewBuffer();
    assert(Upload(frame, 16, 0));
    gfx->count = 3;
    try
    {
        queue.Reconfigure(gfx);
        assert(false);
    }
    catch (const std::bad_alloc&) {}
    assert(queue.IsEmpty());
    frame->DrawBuffer();
    assert(frame->Length() == 0 && gfx->output.size() == 16);
    gfx->count = 16;
    queue.Reconfigure(gfx);
    assert(Upload(queue.GetNewBuffer(), 16, 0));
}
