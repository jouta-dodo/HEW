#include "Graphics.h"
#include<d3dcompiler.h>
#include<wincodec.h>
#include<vector>
#include<string>
#include<iostream>

#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"d3dcompiler.lib")
#pragma comment(lib,"windowscodecs.lib")

//static変数の実体
ComPtr<ID3D11Device> Graphics::s_device;
ComPtr<ID3D11DeviceContext> Graphics::s_context;
ComPtr<IDXGISwapChain> Graphics::s_swapChain;
ComPtr<ID3D11RenderTargetView> Graphics::s_renderTargetView;
ComPtr<ID3D11Buffer>Graphics::s_vertexBuffer;
ComPtr<ID3D11VertexShader>Graphics::s_vertexShader;
ComPtr<ID3D11PixelShader>Graphics::s_pixelShader;
ComPtr<ID3D11InputLayout>Graphics::s_inputLayout;

ComPtr<ID3D11SamplerState> Graphics::s_samplerState;
ComPtr<ID3D11ShaderResourceView> Graphics::s_whiteTexture;

int Graphics::s_screenWidth = 0;
int Graphics::s_screenHeight = 0;

bool Graphics::Init(HWND hwnd, int width, int height)
{
	CoInitialize(nullptr);

	s_screenWidth = width;
	s_screenHeight = height;

	if (!hwnd)
	{
		MessageBox(nullptr, L"ウィンドウ作成失敗", L"原因特定", MB_OK);
		return false;
	}

	//スワップチェーン
	DXGI_SWAP_CHAIN_DESC sd = {};
	sd.BufferCount = 1;
	sd.BufferDesc.Width = width;
	sd.BufferDesc.Height = height;
	sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferDesc.RefreshRate.Numerator = 60;
	sd.BufferDesc.RefreshRate.Denominator = 1;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.OutputWindow = hwnd;
	sd.SampleDesc.Count = 1;
	sd.SampleDesc.Quality = 0;
	sd.Windowed = TRUE;

	D3D_FEATURE_LEVEL featurLevel = D3D_FEATURE_LEVEL_11_0;

	HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, &featurLevel, 1, D3D11_SDK_VERSION, &sd, &s_swapChain, &s_device, nullptr, &s_context);
	if (FAILED(hr))
	{
		MessageBox(nullptr, L"DirectX初期化失敗", L"原因特定", MB_OK);
		return false;
	}

	//レンダーターゲットビュー
	ComPtr<ID3D11Texture2D>backBuffer;
	hr = s_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
	if (FAILED(hr))
	{
		MessageBox(nullptr, L"バックバッファー取得エラー", L"原因特定", MB_OK);
		return false;
	}
	hr = s_device->CreateRenderTargetView(backBuffer.Get(), nullptr, &s_renderTargetView);
	if (FAILED(hr))
	{
		MessageBox(nullptr, L"レンダーターゲット作成エラー", L"原因特定", MB_OK);
		return false;
	}

	s_context->OMSetRenderTargets(1, s_renderTargetView.GetAddressOf(), nullptr);

	//ビューポート
	D3D11_VIEWPORT vp = {};
	vp.Width = (FLOAT)width;
	vp.Height = (FLOAT)height;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	vp.TopLeftX = 0;
	vp.TopLeftY = 0;
	s_context->RSSetViewports(1, &vp);

	ComPtr<ID3DBlob> vsBlob, psBlob, errorBlob;

	// 頂点シェーダーの読み込み
	hr = D3DCompileFromFile(L"Shader.hlsl", nullptr, nullptr, "VS_Main", "vs_5_0", 0, 0, &vsBlob, &errorBlob);
	if (FAILED(hr)) {
		if (errorBlob) OutputDebugStringA((char*)errorBlob->GetBufferPointer());
		MessageBox(hwnd, L"頂点シェーダーの読み込みエラー", L"エラー", MB_OK);// エラー内容をVSの出力に出す！
		return false;
	}

	// ピクセルシェーダーの読み込み
	hr = D3DCompileFromFile(L"Shader.hlsl", nullptr, nullptr, "PS_Main", "ps_5_0", 0, 0, &psBlob, &errorBlob);
	if (FAILED(hr))
	{
		if (errorBlob) OutputDebugStringA((char*)errorBlob->GetBufferPointer());
		MessageBox(hwnd, L"ピクセルシェーダーの読み込みエラー", L"エラー", MB_OK);
		return false;
	}

	s_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &s_vertexShader);
	s_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &s_pixelShader);

	// 入力レイアウトの作成
	D3D11_INPUT_ELEMENT_DESC layout[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,28,D3D11_INPUT_PER_VERTEX_DATA,0},
	};
	s_device->CreateInputLayout(layout, 3, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &s_inputLayout);

	// 頂点バッファの作成
	D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = sizeof(Vertex) * 4;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	s_device->CreateBuffer(&bd, nullptr, &s_vertexBuffer);
	if (FAILED(hr))
	{
		MessageBox(nullptr, L"頂点バッファの作成エラー", L"原因特定", MB_OK);
		return false;
	}

	//画像の拡大縮小の管理
	D3D11_SAMPLER_DESC sampDesc = {};
	sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
	sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
	s_device->CreateSamplerState(&sampDesc, &s_samplerState);

	D3D11_TEXTURE2D_DESC td = {};
	td.Width = 1;
	td.Height = 1;
	td.MipLevels = 1;
	td.ArraySize = 1;
	td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	td.SampleDesc.Count = 1;
	td.Usage = D3D11_USAGE_DEFAULT;
	td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	unsigned int whitePixel = 0xFFFFFFFF;
	D3D11_SUBRESOURCE_DATA sdData = {};
	sdData.pSysMem = &whitePixel;
	sdData.SysMemPitch = 4;
	ComPtr<ID3D11Texture2D>whiteTex;
	s_device->CreateTexture2D(&td, &sdData, &whiteTex);
	s_device->CreateShaderResourceView(whiteTex.Get(), nullptr, &s_whiteTexture);

	return true;
}

void Graphics::Uninit()
{
	s_whiteTexture.Reset();
	s_samplerState.Reset();
	s_vertexBuffer.Reset();
	s_inputLayout.Reset();
	s_vertexShader.Reset();
	s_pixelShader.Reset();
	s_renderTargetView.Reset();
	s_swapChain.Reset();
	s_context.Reset();
	s_device.Reset();

	CoUninitialize(); //片付け
}

static std::wstring EnsurePngFile(const std::wstring& filename)
{
	size_t dotPos = filename.find_last_of(L'.');
	if (dotPos == std::wstring::npos) return filename;

	std::wstring ext = filename.substr(dotPos);
	for (auto& c : ext)c = towlower(c);
	if (ext == L".png")
	{
		return filename;
	}

	std::wstring pngPath = filename.substr(0, dotPos) + L".png";

	if (GetFileAttributesW(pngPath.c_str()) != INVALID_FILE_ATTRIBUTES)
	{
		return pngPath;
	}

	if (GetFileAttributesW(filename.c_str()) == INVALID_FILE_ATTRIBUTES)
	{
		return filename;
	}

	ComPtr<IWICImagingFactory>factory;
	if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)))) return filename;

	ComPtr<IWICBitmapDecoder> decoder;
	if (FAILED(factory->CreateDecoderFromFilename(filename.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder))) return filename;

	ComPtr<IWICBitmapFrameDecode>frame;
	if (FAILED(decoder->GetFrame(0, &frame))) return filename;

	ComPtr<IWICStream>stream;
	if (FAILED(factory->CreateStream(&stream))) return filename;
	if (FAILED(stream->InitializeFromFilename(pngPath.c_str(), GENERIC_WRITE))) return filename;

	ComPtr<IWICBitmapEncoder> encoder;
	if (FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder))) return filename;
	if (FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache))) return filename;

	ComPtr<IWICBitmapFrameEncode> frameEncode;
	if (FAILED(encoder->CreateNewFrame(&frameEncode, nullptr))) return filename;
	if (FAILED(frameEncode->Initialize(nullptr))) return filename;
	if (FAILED(frameEncode->WriteSource(frame.Get(), nullptr))) return filename;

	frameEncode->Commit();
	encoder->Commit();

	std::cout << "ログ:PNG以外の画像を検出したので.pngに変換しました\n";
	return pngPath;
}
ComPtr<ID3D11ShaderResourceView> Graphics::LoadTexture(const wchar_t* filename)
{
	ComPtr<ID3D11ShaderResourceView> srv;
	ComPtr<IWICImagingFactory> wicFactory;
	if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wicFactory)))) return nullptr;

	ComPtr<IWICBitmapDecoder> decoder;
	if (FAILED(wicFactory->CreateDecoderFromFilename(filename, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder))) return nullptr;

	ComPtr<IWICBitmapFrameDecode> frame;
	if (FAILED(decoder->GetFrame(0, &frame))) return nullptr;

	ComPtr<IWICFormatConverter> converter;
	if (FAILED(wicFactory->CreateFormatConverter(&converter))) return nullptr;
	if (FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) return nullptr;

	UINT width, height;
	converter->GetSize(&width, &height);
	std::vector<BYTE>pixels(width * height * 4);
	if (FAILED(converter->CopyPixels(nullptr, width * 4, pixels.size(), pixels.data()))) return nullptr;

	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = width;
	desc.Height = height;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = pixels.data();
	initData.SysMemPitch = width * 4;

	ComPtr<ID3D11Texture2D> texture;
	if (FAILED(s_device->CreateTexture2D(&desc, &initData, &texture))) return nullptr;
	if (FAILED(s_device->CreateShaderResourceView(texture.Get(), nullptr, &srv))) return nullptr;

	return srv;
}

void Graphics::BeginDraw(const ColorF& clearColor)
{
	if (!s_context)return;
	float color[4] = { clearColor.r,clearColor.g,clearColor.b,clearColor.a };
	s_context->ClearRenderTargetView(s_renderTargetView.Get(), color);
}

void Graphics::EndDraw()
{
	if (!s_swapChain)return;
	s_swapChain->Present(1, 0);
}

void Graphics::DrawRect(float x, float y, float w, float h, const ColorF& color)
{
	DrawImage(x, y, w, h, s_whiteTexture, color);
}

void Graphics::DrawImage(float x, float y, float w, float h, ComPtr<ID3D11ShaderResourceView> texture, const ColorF& color)
{
	if (!s_context || !s_vertexBuffer || !texture)return;

	float fWidth = (float)s_screenWidth;
	float fHeight = (float)s_screenHeight;

	float left = (x / s_screenWidth) * 2.0f - 1.0f;
	float right = ((x + w) / s_screenWidth) * 2.0f - 1.0f;
	float top = -((y / s_screenHeight) * 2.0f - 1.0f);
	float bottom = -(((y + h) / s_screenHeight) * 2.0f - 1.0f);

	Vertex vertices[4] =
	{
		{left,top,0.0f,color.r,color.g,color.b,color.a,0.0f,0.0f},
		{right,top,0.0f,color.r,color.g,color.b,color.a,1.0f,0.0f},
		{left,bottom,0.0f,color.r,color.g,color.b,color.a,0.0f,1.0f},
		{right,bottom,0.0f,color.r,color.g,color.b,color.a,1.0f,1.0f}
	};

	D3D11_MAPPED_SUBRESOURCE mappedResource;
	s_context->Map(s_vertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	memcpy(mappedResource.pData, vertices, sizeof(vertices));
	s_context->Unmap(s_vertexBuffer.Get(), 0);

	UINT stride = sizeof(Vertex);
	UINT offset = 0;
	s_context->IASetInputLayout(s_inputLayout.Get());
	s_context->IASetVertexBuffers(0, 1, s_vertexBuffer.GetAddressOf(), &stride, &offset);
	s_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	s_context->VSSetShader(s_vertexShader.Get(), nullptr, 0);
	s_context->PSSetShader(s_pixelShader.Get(), nullptr, 0);

	s_context->PSSetShaderResources(0, 1, texture.GetAddressOf());
	s_context->PSSetSamplers(0, 1, s_samplerState.GetAddressOf());
	s_context->Draw(4, 0);
}

void Graphics::DrawDashedBorder(float x, float y, float w, float h, const ColorF& color, float dashLength, float thickness)
{
	auto DrawDashLine = [&](float startX, float startY, float endX, float endY)
		{
			float dx = endX - startX;
			float dy = endY - startY;
			float length = sqrtf(dx * dx + dy * dy);
			int segments = static_cast<int>(length / dashLength);

			for (int i = 0;i < segments;i++)
			{
				if (i % 2 == 1) continue;

				float t1 = (float)i / segments;
				float t2 = (float)(i + 1) / segments;

				float x1 = startX + dx * t1;
				float y1 = startY + dy * t1;
				float x2 = startX + dx * t2;
				float y2 = startY + dy * t2;

				if (abs(dx) > abs(dy))
				{
					DrawRect(x1, y1 - thickness * 0.5f, (x2 - x1), thickness, color);
				}
				else
				{
					DrawRect(x1 - thickness * 0.5f, y1, thickness, (y2 - y1), color);
				}
			}
		};
	DrawDashLine(x, y, x + w, y);
	DrawDashLine(x + w, y, x + w, y + h);
	DrawDashLine(x + w, y + h, x, y + h);
	DrawDashLine(x, y + h, x, y);
}

void Graphics::DrawImageUV(float x, float y,float w,float h,ComPtr<ID3D11ShaderResourceView>texture,float u0,float v0,float u1,float v1,const ColorF& color)
{
	if (!s_context || !s_vertexBuffer || texture.Get() == nullptr)return;

	float fWidth = (float)s_screenWidth;
	float fHeight = (float)s_screenHeight;

	float left = (x / fWidth) * 2.0f - 1.0f;
	float right = ((x + w) / fWidth) * 2.0f - 1.0f;
	float top = -((y / fHeight) * 2.0f - 1.0f);
	float bottom = -(((y + h) / fHeight) * 2.0f - 1.0f);

	Vertex vertices[4] =
	{
		{left,top,0.0f,color.r,color.g,color.b,color.a,u0,v0},
		{right,top,0.0f,color.r,color.g,color.b,color.a,u1,v0},
		{left,bottom,0.0f,color.r,color.g,color.b,color.a,u0,v1},
		{right,bottom,0.0f,color.r,color.g,color.b,color.a,u1,v1}
	};

	D3D11_MAPPED_SUBRESOURCE mappedResource;
	s_context->Map(s_vertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	memcpy(mappedResource.pData, vertices, sizeof(vertices));
	s_context->Unmap(s_vertexBuffer.Get(), 0);

	UINT stride = sizeof(Vertex);
	UINT offset = 0;
	s_context->IASetInputLayout(s_inputLayout.Get());
	s_context->IASetVertexBuffers(0, 1, s_vertexBuffer.GetAddressOf(), &stride, &offset);
	s_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	s_context->VSSetShader(s_vertexShader.Get(), nullptr, 0);
	s_context->PSSetShader(s_pixelShader.Get(), nullptr, 0);

	ID3D11ShaderResourceView* pTex = texture.Get();
	s_context->PSSetShaderResources(0, 1, &pTex);
	s_context->PSSetSamplers(0, 1, s_samplerState.GetAddressOf());
	s_context->Draw(4, 0);
}