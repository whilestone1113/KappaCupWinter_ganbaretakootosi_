#include "k2EngineLowPreCompile.h"
#include "FontEngine.h"

using namespace std;
using namespace DirectX;

namespace nsK2EngineLow {
	FontEngine::~FontEngine()
	{
		if (m_srvDescriptorHeap != nullptr) {
			m_srvDescriptorHeap->Release();
		}
	}
	void FontEngine::Init()
	{
		auto d3dDevice = g_graphicsEngine->GetD3DDevice();

		// ディスクリプタヒープを作成。
		D3D12_DESCRIPTOR_HEAP_DESC srvHeapDesc = {};

		srvHeapDesc.NumDescriptors = enFontType_Num;
		srvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		srvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		auto hr = d3dDevice->CreateDescriptorHeap(&srvHeapDesc, IID_PPV_ARGS(&m_srvDescriptorHeap));

		ResourceUploadBatch re(d3dDevice);
		re.Begin();
		// SpriteBatchのパイプラインステートを作成する。
		RenderTargetState renderTargetState;
		renderTargetState.rtvFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
		renderTargetState.numRenderTargets = 1;
		renderTargetState.dsvFormat = DXGI_FORMAT_D32_FLOAT;
		renderTargetState.sampleMask = UINT_MAX;
		renderTargetState.sampleDesc.Count = 1;

		SpriteBatchPipelineStateDescription sprBatchDesc(renderTargetState);

		D3D12_VIEWPORT viewport;
		viewport.TopLeftX = 0.0f;
		viewport.TopLeftY = 0.0f;
		viewport.Width = static_cast<FLOAT>(1920);
		viewport.Height = static_cast<FLOAT>(1080);
		// Spriteバッチを作成。
		m_spriteBatch = make_unique<SpriteBatch>(
			d3dDevice,
			re,
			sprBatchDesc,
			&viewport);
		// SpriteFontを作成。
		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = m_srvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
		D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = m_srvDescriptorHeap->GetGPUDescriptorHandleForHeapStart();
		m_spriteFont[enFontType_Default] = make_unique<SpriteFont>(
			d3dDevice,
			re,
			L"Assets/font/myfile.spritefont",
			cpuHandle,
			gpuHandle);
		// Missing glyph -> draw "?" instead of throwing (abort).
		m_spriteFont[enFontType_Default]->SetDefaultCharacter(L'?');

		// 筆文字フォント(ファイルがあれば読み込む)。
		const wchar_t* brushFontPath = L"Assets/font/brush.spritefont";
		if (GetFileAttributesW(brushFontPath) != INVALID_FILE_ATTRIBUTES) {
			UINT increment = d3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
			cpuHandle.ptr += increment;
			gpuHandle.ptr += increment;
			m_spriteFont[enFontType_Brush] = make_unique<SpriteFont>(
				d3dDevice,
				re,
				brushFontPath,
				cpuHandle,
				gpuHandle);
			// 同じ大きさ(scale)で、いつものフォントと同じくらいの大きさに見えるようにする。
			// 全角1文字の送り幅(次の文字までの幅)で比べる。
			auto getAdvance = [](const SpriteFont* font) {
				const SpriteFont::Glyph* glyph = font->FindGlyph(L'あ');
				return glyph->XOffset + (float)(glyph->Subrect.right - glyph->Subrect.left) + glyph->XAdvance;
			};
			float baseWidth = getAdvance(m_spriteFont[enFontType_Default].get());
			float brushWidth = getAdvance(m_spriteFont[enFontType_Brush].get());
			if (baseWidth > 0.0f && brushWidth > 0.0f) {
				m_fontScale[enFontType_Brush] = baseWidth / brushWidth;
			}
		}

		re.End(g_graphicsEngine->GetCommandQueue());
	}

	void FontEngine::BeginDraw(RenderContext& rc)
	{
		auto commandList = g_graphicsEngine->GetCommandList();
		auto d3dDevice = g_graphicsEngine->GetD3DDevice();
		m_spriteBatch->Begin(
			commandList,
			SpriteSortMode_Deferred,
			g_matIdentity
		);
		commandList->SetDescriptorHeaps(1, &m_srvDescriptorHeap);
	}
	void FontEngine::EndDraw(RenderContext& rc)
	{
		m_spriteBatch->End();
	}

	void FontEngine::Draw(
		const wchar_t* text,
		const Vector2& position,
		const Vector4& color,
		float rotation,
		float scale,
		Vector2 pivot,
		EnFontType fontType
	)
	{
		SpriteFont* spriteFont = m_spriteFont[fontType].get();
		float fontScale = m_fontScale[fontType];
		if (spriteFont == nullptr) {
			// 読み込めていないフォントは、いつものフォントで描く。
			spriteFont = m_spriteFont[enFontType_Default].get();
			fontScale = 1.0f;
		}
		// ピボットはフォントの画像のピクセル単位なので、大きさの倍率で割る。
		spriteFont->DrawString(
			m_spriteBatch.get(),
			text,
			position.vec,
			color,
			rotation,
			DirectX::XMFLOAT2(pivot.x / fontScale, pivot.y / fontScale),
			scale * fontScale
		);
	}
}