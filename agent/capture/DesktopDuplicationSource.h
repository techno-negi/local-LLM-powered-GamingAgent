// agent/capture/DesktopDuplicationSource.h
#pragma once
#include "agent/capture/ICaptureSource.h"
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

namespace agent {

class DesktopDuplicationSource final : public ICaptureSource {
public:
    bool initialize(const AgentConfig& cfg) override;
    std::unique_ptr<Frame> nextFrame() override;
    void shutdown() override;

private:
    bool createDevice();
    bool duplicateOutput();

    Microsoft::WRL::ComPtr<ID3D11Device>        device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<IDXGIOutputDuplication> duplication_;
    Microsoft::WRL::ComPtr<ID3D11Texture2D>      staging_;
    DXGI_OUTPUT_DESC outputDesc_{};
    bool initialized_{false};
};

} // namespace agent