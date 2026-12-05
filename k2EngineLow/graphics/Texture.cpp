#include "k2EngineLowPreCompile.h"
#include "Texture.h"
#include <string>

namespace nsK2EngineLow {
	namespace {
		// 読み込んだ DDS テクスチャのキャッシュ(ファイルパス → テクスチャ)
		//  ・同じ画像を Init するたびにファイルから読み直さない(画面を作り直す時の処理落ち対策)
		//  ・ディスクの読み込みが一瞬失敗しても、前に読めた画像が出るようにする
		//  ※キャッシュが参照を1つ持ち続けるので、ゲームが終わるまで解放されない
		struct CachedDDSTexture {
			ID3D12Resource* texture;
			bool isCubemap;
		};
		std::map<std::wstring, CachedDDSTexture>& GetDDSTextureCache()
		{
			static std::map<std::wstring, CachedDDSTexture> cache;
			return cache;
		}
		const int DDS_LOAD_RETRY = 30;	// 読み込みに失敗した時に、やり直す回数
	}
	Texture::Texture(const wchar_t* filePath)
	{
		InitFromDDSFile(filePath);
	}
	Texture::~Texture()
	{
		Release();
	}
	void Texture::Release()
	{
		ReleaseD3D12Object(m_texture);
	}
	void Texture::InitFromDDSFile(const wchar_t* filePath)
	{
		Release();
		//DDSファイルからテクスチャをロード。
		LoadTextureFromDDSFile(filePath);

	}
	void Texture::InitFromD3DResource(ID3D12Resource* texture)
	{
		Release();
		m_texture = texture;
		m_texture->AddRef();
		m_textureDesc = m_texture->GetDesc();
	}
	void Texture::IniteFromTexture(Texture& texture)
	{
		Release();
		InitFromD3DResource(texture.Get());
		m_isCubemap = texture.m_isCubemap;
	}
	void Texture::InitFromMemory(const char* memory, unsigned int size)
	{
		Release();
		//DDSファイルからテクスチャをロード。
		LoadTextureFromMemory(memory, size);

	}
	void Texture::LoadTextureFromMemory(const char* memory, unsigned int size
	)
	{
		Release();
		auto device = g_graphicsEngine->GetD3DDevice();
		DirectX::ResourceUploadBatch re(device);
		re.Begin();
		ID3D12Resource* texture;
		auto hr = DirectX::CreateDDSTextureFromMemoryEx(
			device,
			re,
			(const uint8_t*)memory,
			size,
			0,
			D3D12_RESOURCE_FLAG_NONE,
			0,
			&texture
		);
		re.End(g_graphicsEngine->GetCommandQueue());

		if (FAILED(hr)) {
			//テクスチャの作成に失敗しました。
			return;
		}

		m_texture = texture;
		m_textureDesc = m_texture->GetDesc();
	}
	void Texture::LoadTextureFromDDSFile(const wchar_t* filePath)
	{
		Release();
		// 前に読んだことがあれば、それを使う
		auto& cache = GetDDSTextureCache();
		auto cached = cache.find(filePath);
		if (cached != cache.end()) {
			m_texture = cached->second.texture;
			m_texture->AddRef();
			m_isCubemap = cached->second.isCubemap;
			m_textureDesc = m_texture->GetDesc();
			return;
		}
		auto device = g_graphicsEngine->GetD3DDevice();
		ID3D12Resource* texture = nullptr;
		HRESULT hr = E_FAIL;
		// ディスクの読み込みが一瞬失敗することがあるので、少し待って何回かやり直す
		for (int tryNo = 0; tryNo < DDS_LOAD_RETRY && FAILED(hr); tryNo++) {
			if (tryNo > 0) {
				Sleep(100);
			}
			DirectX::ResourceUploadBatch re(device);
			re.Begin();
			hr = DirectX::CreateDDSTextureFromFileEx(
				device,
				re,
				filePath,
				0,
				D3D12_RESOURCE_FLAG_NONE,
				0,
				&texture,
				nullptr,
				&m_isCubemap
			);
			re.End(g_graphicsEngine->GetCommandQueue());
		}

		if (SUCCEEDED(hr)) {
			// キャッシュにも1つ参照を持たせておく
			texture->AddRef();
			cache[filePath] = { texture, m_isCubemap };
		}
		if (FAILED(hr)) {
			//テクスチャの作成に失敗しました。
			return;
		}

		m_texture = texture;
		m_textureDesc = m_texture->GetDesc();
	}

	void Texture::RegistShaderResourceView(D3D12_CPU_DESCRIPTOR_HANDLE descriptorHandle, int bufferNo)
	{
		if (m_texture) {
			auto device = g_graphicsEngine->GetD3DDevice();
			D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.Format = m_textureDesc.Format;
			if (m_isCubemap) {
				srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
			}
			else {
				srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			}
			srvDesc.Texture2D.MipLevels = m_textureDesc.MipLevels;
			device->CreateShaderResourceView(m_texture, &srvDesc, descriptorHandle);
		}
	}
}