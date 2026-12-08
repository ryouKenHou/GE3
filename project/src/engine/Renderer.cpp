#include "Renderer.h"
#include "WindowManager.h"

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "dxcompiler.lib")
#pragma comment(lib, "dinput8.lib")


// ================= Function Definitions =================
void  Renderer::CreateDefaultPSO() {
	psoManager_.Initialize(device.Get());
}

// ========================= Function Definitions =========================
// Initialize the engine with the specified width and height
void Renderer::Initialize(WindowManager* windowManager) {
	windowManager_ = windowManager;
	clientHeight = windowManager_->GetClientHeight();
	clientWidth = windowManager_->GetClientWidth();

	InitializeFixFPS();

	SetUnhandledExceptionFilter(ExportDump);
	HREFTYPE hr = CoInitializeEx(0, COINIT_MULTITHREADED);
	assert(SUCCEEDED(hr));

	// 1. デバイスの生成
	InitializeDevice();

	// WinApp / Window 初始化

	// 2. コマンド関連の初期化
	InitializeCommand();

	// 3. スワップチェーンの生成
	CreateSwapChain();

	// 4. 各種ディスクリプタヒープの生成
	CreateDescriptorHeaps();

	// 5. 深度バッファの生成
	CreateDepthBuffer();

	// 6. レンダーターゲットビューの初期化
	InitializeRenderTargetViews();

	// 7. 深度ステンシルビューの初期化
	InitializeDepthStencilView();

	// 7b. オフスクリーンシーンターゲットの生成（アウトラインポストプロセス用）
	CreateSceneRenderTargets();

	// 8. フェンスの初期化
	InitializeFence();

	// 9. ビューポート矩形の初期化
	InitializeViewport();

	// 10. シザリング矩形の初期化
	InitializeScissorRect();

	// 其他子系統與 Pipeline 初期化
	CreateDefaultPSO();	
	InitializeLight();

	// 11. ImGuiの初期化
#ifdef _DEBUG
	InitializeImGui();
#endif
}

void Renderer::PreDraw() {
#ifdef _DEBUG
	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
#endif
	UINT backBufferIndex = swapChain->GetCurrentBackBufferIndex();
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = swapChainTargets[backBufferIndex].Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	commandList->ResourceBarrier(1, &barrier);

	// Scene geometry is rendered into the offscreen color + normal MRT so the Roberts Cross
	// outline pass can later sample them (and the depth buffer) before compositing to the backbuffer.
	if (sceneTargetsAreShaderResource_) {
		D3D12_RESOURCE_BARRIER sceneBarriers[2]{};
		sceneBarriers[0].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		sceneBarriers[0].Transition.pResource = sceneColorTarget_.Get();
		sceneBarriers[0].Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
		sceneBarriers[0].Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
		sceneBarriers[1].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		sceneBarriers[1].Transition.pResource = sceneNormalTarget_.Get();
		sceneBarriers[1].Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
		sceneBarriers[1].Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
		commandList->ResourceBarrier(2, sceneBarriers);
		sceneTargetsAreShaderResource_ = false;
	}
	if (depthIsShaderResource_) {
		D3D12_RESOURCE_BARRIER depthBarrier{};
		depthBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		depthBarrier.Transition.pResource = depthStencilResource.Get();
		depthBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
		depthBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_DEPTH_WRITE;
		commandList->ResourceBarrier(1, &depthBarrier);
		depthIsShaderResource_ = false;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE sceneRtvHandles[] = { sceneColorRtvHandle_, sceneNormalRtvHandle_ };
	commandList->OMSetRenderTargets(2, sceneRtvHandles, FALSE, &dsvHandle_);

	float clearColor[] = { 0.1f, 0.25f, 0.5f, 1.0f };
	float clearNormal[] = { 0.5f, 0.5f, 1.0f, 1.0f };
	commandList->ClearRenderTargetView(sceneColorRtvHandle_, clearColor, 0, nullptr);
	commandList->ClearRenderTargetView(sceneNormalRtvHandle_, clearNormal, 0, nullptr);
	commandList->ClearDepthStencilView(dsvHandle_, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

	ID3D12DescriptorHeap* descriptorHeaps[] = { srvAllocator_.GetHeap() };
	commandList->SetDescriptorHeaps(1, descriptorHeaps);	

	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissorRect);
}

void Renderer::DrawOutlinePass() {
	// Transition scene color/normal targets and the depth buffer from render-target/depth-write
	// to pixel-shader-resource so the Roberts Cross shader can sample them.
	D3D12_RESOURCE_BARRIER toSrvBarriers[3]{};
	toSrvBarriers[0].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	toSrvBarriers[0].Transition.pResource = sceneColorTarget_.Get();
	toSrvBarriers[0].Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	toSrvBarriers[0].Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	toSrvBarriers[1].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	toSrvBarriers[1].Transition.pResource = sceneNormalTarget_.Get();
	toSrvBarriers[1].Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	toSrvBarriers[1].Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	toSrvBarriers[2].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	toSrvBarriers[2].Transition.pResource = depthStencilResource.Get();
	toSrvBarriers[2].Transition.StateBefore = D3D12_RESOURCE_STATE_DEPTH_WRITE;
	toSrvBarriers[2].Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	commandList->ResourceBarrier(3, toSrvBarriers);
	sceneTargetsAreShaderResource_ = true;
	depthIsShaderResource_ = true;

	// Composite into the swapchain backbuffer (already RENDER_TARGET from PreDraw) so that
	// subsequent sprite/UI drawing lands on top of the outlined scene.
	UINT backBufferIndex = swapChain->GetCurrentBackBufferIndex();
	commandList->OMSetRenderTargets(1, &rtvHandles[backBufferIndex], FALSE, nullptr);

	ID3D12PipelineState* pso = psoManager_.GetPSO(PSOType::RobertsCrossOutline);
	ID3D12RootSignature* rootSig = psoManager_.GetRootSignature(rootSignatureType::PostProcess);
	commandList->SetPipelineState(pso);
	commandList->SetGraphicsRootSignature(rootSig);
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	commandList->SetGraphicsRootDescriptorTable(0, sceneColorSrvGpuHandle_);
	commandList->SetGraphicsRootDescriptorTable(1, sceneNormalSrvGpuHandle_);
	commandList->SetGraphicsRootDescriptorTable(2, depthSrvGpuHandle_);
	commandList->SetGraphicsRootConstantBufferView(3, outlineParamsResource_->GetGPUVirtualAddress());

	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissorRect);
	commandList->DrawInstanced(3, 1, 0, 0);
}

void Renderer::PostDraw() {
#ifdef _DEBUG
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList.Get());
#endif
	UINT backBufferIndex = swapChain->GetCurrentBackBufferIndex();
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = swapChainTargets[backBufferIndex].Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	commandList->ResourceBarrier(1, &barrier);

	HRESULT hr = commandList->Close();
	assert(SUCCEEDED(hr));

	ID3D12CommandList* commandLists[] = { commandList.Get() };
	commandQueue->ExecuteCommandLists(1, commandLists);

	swapChain->Present(1, 0);
	fenceValue++;
	commandQueue->Signal(fence.Get(), fenceValue);
	if (fence->GetCompletedValue() != fenceValue) {
		HANDLE event = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		fence->SetEventOnCompletion(fenceValue, event); 
		WaitForSingleObject(event, INFINITE);
		CloseHandle(event);
	}

	UpdateFixFPS();

	hr = commandAllocator->Reset();
	assert(SUCCEEDED(hr));
	hr = commandList->Reset(commandAllocator.Get(), nullptr);

}

void Renderer::Finalize() {
	textureManager_.Clear();
	CloseHandle(fenceEvent);

#ifdef _DEBUG
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
#endif

	device.Reset();
}

// ========================= Exception Handling =========================
LONG WINAPI  Renderer::ExportDump(EXCEPTION_POINTERS* exception) {
	SYSTEMTIME time;
	GetLocalTime(&time);
	wchar_t filePath[MAX_PATH] = { 0 };
	CreateDirectory(L"./dump", nullptr);
	StringCchPrintfW(filePath, MAX_PATH, L"./dump/%04d-%02d%02d-%02d%02d%02d.dmp",
		time.wYear, time.wMonth, time.wDay,
		time.wHour, time.wMinute, time.wSecond);
	HANDLE dumpFileHandle = CreateFile(filePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_WRITE | FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
	DWORD processId = GetCurrentProcessId();
	DWORD threadId = GetCurrentThreadId();

	MINIDUMP_EXCEPTION_INFORMATION minidumpInformation{ 0 };
	minidumpInformation.ThreadId = threadId;
	minidumpInformation.ExceptionPointers = exception;
	minidumpInformation.ClientPointers = TRUE;

	MiniDumpWriteDump(GetCurrentProcess(), processId, dumpFileHandle, MiniDumpNormal, &minidumpInformation, nullptr, nullptr);

	return EXCEPTION_EXECUTE_HANDLER;
}

// ========================= Shader Compilation =========================
IDxcBlob* Renderer::CompileShader(
	const std::wstring& filePath,
	const wchar_t* profile,
	IDxcUtils* dxcUtils,
	IDxcCompiler3* dxcCompiler,
	IDxcIncludeHandler* includeHandler
) {
	// read file
	Log::LogMessage(ConvertString(std::format(L"Begin CompileShader: path:{}, profile:{}.\n", filePath, profile)));
	IDxcBlobEncoding* shaderSource = nullptr;
	HRESULT hr = dxcUtils->LoadFile(filePath.c_str(), nullptr, &shaderSource);
	assert(SUCCEEDED(hr));

	DxcBuffer shaderSourceBuffer;
	shaderSourceBuffer.Ptr = shaderSource->GetBufferPointer();
	shaderSourceBuffer.Size = shaderSource->GetBufferSize();
	shaderSourceBuffer.Encoding = DXC_CP_UTF8;

	// compile
	LPCWSTR arguments[] = {
		filePath.c_str(),
		L"-E", L"main",
		L"-T", profile,
		L"-Zi", L"-Qembed_debug",
		L"-Od",
		L"-Zpr",
	};

	IDxcResult* shaderResult = nullptr;
	hr = dxcCompiler->Compile(
		&shaderSourceBuffer,
		arguments,
		_countof(arguments),
		includeHandler,
		IID_PPV_ARGS(&shaderResult)
	);
	assert(SUCCEEDED(hr));

	// check error
	IDxcBlobUtf8* shaderError = nullptr;
	shaderResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&shaderError), nullptr);
	if (shaderError != nullptr && shaderError->GetStringLength() > 0) {
		Log::LogMessage(shaderError->GetStringPointer());
		assert(false);
	}

	// get result
	IDxcBlob* shaderBlob = nullptr;
	hr = shaderResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shaderBlob), nullptr);
	assert(SUCCEEDED(hr));

	Log::LogMessage(ConvertString(std::format(L"Compile Succeeded: path:{}, profile:{}.\n", filePath, profile)));
	shaderSource->Release();
	shaderResult->Release();
	return shaderBlob;
}

DescriptorHandle Renderer::LoadTexture(const std::string& filePath) {
	return textureManager_.Load(filePath, device.Get(), commandList.Get(), srvAllocator_);
}

D3D12_CPU_DESCRIPTOR_HANDLE Renderer::GetCPUDescriptorHandle(ID3D12DescriptorHeap* descriptorHeap, uint32_t descriptorSize, uint32_t index) {
	D3D12_CPU_DESCRIPTOR_HANDLE handle = descriptorHeap->GetCPUDescriptorHandleForHeapStart();
	handle.ptr += index * descriptorSize;
	return handle;
}

D3D12_GPU_DESCRIPTOR_HANDLE Renderer::GetGPUDescriptorHandle(ID3D12DescriptorHeap* descriptorHeap, uint32_t descriptorSize, uint32_t index) {
	D3D12_GPU_DESCRIPTOR_HANDLE handle = descriptorHeap->GetGPUDescriptorHandleForHeapStart();
	handle.ptr += index * descriptorSize;
	return handle;
}

void  Renderer::InitializeFixFPS() {
	reference_ = std::chrono::steady_clock::now();
}

void Renderer::UpdateFixFPS() {
	const std::chrono::microseconds kMinTime(uint64_t(1000000.0f / 60.f));
	const std::chrono::microseconds kMinCheckTime(uint64_t(1000000.0f / 65.f));

	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
	std::chrono::microseconds elapsed = std::chrono::duration_cast<std::chrono::microseconds>(now - reference_);

	if (elapsed < kMinCheckTime) {
		while (std::chrono::steady_clock::now() - reference_ < kMinTime) {
			std::this_thread::sleep_for(std::chrono::microseconds(1));
		}
	}
	reference_ = std::chrono::steady_clock::now();
}




// ===========================================================================
//                     Initialize Functions 
// ===========================================================================

Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> Renderer::CreateDescriptorHeap(ID3D12Device* device, D3D12_DESCRIPTOR_HEAP_TYPE type, UINT numDescriptors, bool shaderVisible) {
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptorHeap;
	D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc{};
	descriptorHeapDesc.Type = type;
	descriptorHeapDesc.NumDescriptors = numDescriptors;
	descriptorHeapDesc.Flags = shaderVisible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	HRESULT hr = device->CreateDescriptorHeap(&descriptorHeapDesc, IID_PPV_ARGS(&descriptorHeap));
	assert(SUCCEEDED(hr));
	return descriptorHeap;
}

Microsoft::WRL::ComPtr<ID3D12Resource> Renderer::CreateDepthStencilTextureResource(ID3D12Device* device, int32_t width, int32_t height) {
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Width = width;
	resourceDesc.Height = height;
	resourceDesc.MipLevels = 1;
	resourceDesc.DepthOrArraySize = 1;
	// Typeless so the resource can be viewed both as a DSV (D24_UNORM_S8_UINT) and,
	// later, as an SRV (R24_UNORM_X8_TYPELESS) by the Roberts Cross outline pass.
	resourceDesc.Format = DXGI_FORMAT_R24G8_TYPELESS;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

	D3D12_CLEAR_VALUE depthClearValue{};
	depthClearValue.DepthStencil.Depth = 1.0f;
	depthClearValue.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;

	Microsoft::WRL::ComPtr<ID3D12Resource> resource;
	HRESULT hr = device->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_DEPTH_WRITE,
		&depthClearValue,
		IID_PPV_ARGS(&resource)
	);
	assert(SUCCEEDED(hr));
	return resource;
}

Microsoft::WRL::ComPtr<ID3D12Resource> Renderer::CreateRenderTargetTextureResource(ID3D12Device* device, int32_t width, int32_t height, DXGI_FORMAT format, const float clearColor[4]) {
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Width = width;
	resourceDesc.Height = height;
	resourceDesc.MipLevels = 1;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.Format = format;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

	D3D12_CLEAR_VALUE rtClearValue{};
	rtClearValue.Format = format;
	rtClearValue.Color[0] = clearColor[0];
	rtClearValue.Color[1] = clearColor[1];
	rtClearValue.Color[2] = clearColor[2];
	rtClearValue.Color[3] = clearColor[3];

	Microsoft::WRL::ComPtr<ID3D12Resource> resource;
	HRESULT hr = device->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_RENDER_TARGET,
		&rtClearValue,
		IID_PPV_ARGS(&resource)
	);
	assert(SUCCEEDED(hr));
	return resource;
}


// デバイスの生成
void Renderer::InitializeDevice() {
	HRESULT hr = CreateDXGIFactory(IID_PPV_ARGS(&dxgiFactory));
	assert(SUCCEEDED(hr));

#ifdef _DEBUG
	Microsoft::WRL::ComPtr<ID3D12Debug1> debugController;
	if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController)))) {
		debugController->EnableDebugLayer();
		debugController->SetEnableGPUBasedValidation(TRUE);
	}
#endif

	for (UINT i = 0; dxgiFactory->EnumAdapterByGpuPreference(i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&useAdapter)) != DXGI_ERROR_NOT_FOUND; ++i) {
		DXGI_ADAPTER_DESC3 adapterDesc{};
		hr = useAdapter->GetDesc3(&adapterDesc);
		assert(SUCCEEDED(hr));

		if (!(adapterDesc.Flags & DXGI_ADAPTER_FLAG3_SOFTWARE)) {
			Log::LogMessage(std::format("Use adapter: {}\n", ConvertString(std::wstring(adapterDesc.Description))));
			break;
		}
		useAdapter = nullptr;
	}
	assert(useAdapter != nullptr);

	D3D_FEATURE_LEVEL featureLevels[] = {
		D3D_FEATURE_LEVEL_12_2,
		D3D_FEATURE_LEVEL_12_1,
		D3D_FEATURE_LEVEL_12_0,
	};

	const char* featureLevelStrings[] = { "12.2", "12.1", "12.0" };

	for (size_t i = 0; i < std::size(featureLevels); ++i) {
		hr = D3D12CreateDevice(useAdapter.Get(), featureLevels[i], IID_PPV_ARGS(&device));
		if (SUCCEEDED(hr)) {
			Log::LogMessage(std::format("feature level: {}.\n", featureLevelStrings[i]));
			break;
		}
	}
	assert(device != nullptr);
	Log::LogMessage("Complete create D3D12 device!\n");

#ifdef _DEBUG
	Microsoft::WRL::ComPtr<ID3D12InfoQueue> infoQueue;
	if (SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&infoQueue)))) {
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, TRUE);

		D3D12_MESSAGE_ID deniedIds[] = { D3D12_MESSAGE_ID_RESOURCE_BARRIER_MISMATCHING_COMMAND_LIST_TYPE };
		D3D12_MESSAGE_SEVERITY severities[] = { D3D12_MESSAGE_SEVERITY_INFO };
		D3D12_INFO_QUEUE_FILTER filter{};
		filter.DenyList.NumIDs = _countof(deniedIds);
		filter.DenyList.pIDList = deniedIds;
		filter.DenyList.NumSeverities = _countof(severities);
		filter.DenyList.pSeverityList = severities;
		infoQueue->PushStorageFilter(&filter);
	}
#endif
}

// コマンド関連の初期化
void Renderer::InitializeCommand() {
	D3D12_COMMAND_QUEUE_DESC commandQueueDesc{};
	HRESULT hr = device->CreateCommandQueue(&commandQueueDesc, IID_PPV_ARGS(&commandQueue));
	assert(SUCCEEDED(hr));

	hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator));
	assert(SUCCEEDED(hr));

	hr = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocator.Get(), nullptr, IID_PPV_ARGS(&commandList));
	assert(SUCCEEDED(hr));
}

// スワップチェーンの生成
void Renderer::CreateSwapChain() {
	assert(windowManager_ != nullptr);
	assert(windowManager_->getHwnd() != nullptr);
	assert(IsWindow(windowManager_->getHwnd()));

	swapChainDesc.Width = clientWidth;
	swapChainDesc.Height = clientHeight;
	swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.SampleDesc.Count = 1;
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = 2;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

	HRESULT hr = dxgiFactory->CreateSwapChainForHwnd(
		commandQueue.Get(), windowManager_->getHwnd(), &swapChainDesc, nullptr, nullptr, reinterpret_cast<IDXGISwapChain1**>(swapChain.GetAddressOf())
	);
	assert(SUCCEEDED(hr));
}

// 各種ディスクリプタヒープの生成
void Renderer::CreateDescriptorHeaps() {
	rtvAllocator_.Initialize(device.Get(), D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 4, false);
	srvAllocator_.Initialize(device.Get(), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 228, true);
	dsvAllocator_.Initialize(device.Get(), D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 2, false);

	descriptorSizeRTV = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	descriptorSizeSRV = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);	
	descriptorSizeDSV = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
}

// 深度バッファの生成
void Renderer::CreateDepthBuffer() {
	depthStencilResource = CreateDepthStencilTextureResource(device.Get(), clientWidth, clientHeight);
}

// レンダーターゲットビューの初期化
void Renderer::InitializeRenderTargetViews() {
	HRESULT hr = swapChain->GetBuffer(0, IID_PPV_ARGS(&swapChainTargets[0]));
	assert(SUCCEEDED(hr));
	hr = swapChain->GetBuffer(1, IID_PPV_ARGS(&swapChainTargets[1]));
	assert(SUCCEEDED(hr));

	rtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = GetCPUDescriptorHandle(rtvAllocator_.GetHeap(), descriptorSizeRTV, 0);
	rtvHandles[0] = rtvHandle;
	device->CreateRenderTargetView(swapChainTargets[0].Get(), &rtvDesc, rtvHandles[0]);
	rtvHandles[1] = GetCPUDescriptorHandle(rtvAllocator_.GetHeap(), descriptorSizeRTV, 1);
	device->CreateRenderTargetView(swapChainTargets[1].Get(), &rtvDesc, rtvHandles[1]);
}

// 深度ステンシルビューの初期化
void Renderer::InitializeDepthStencilView() {
	D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
	dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	dsvHandle_ = dsvAllocator_.GetHeap()->GetCPUDescriptorHandleForHeapStart();
	device->CreateDepthStencilView(depthStencilResource.Get(), &dsvDesc, dsvHandle_);

	// Shader-readable view of the same typeless resource, used by the Roberts Cross outline pass.
	D3D12_SHADER_RESOURCE_VIEW_DESC depthSrvDesc{};
	depthSrvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
	depthSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	depthSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	depthSrvDesc.Texture2D.MipLevels = 1;
	DescriptorHandle depthSrvHandle = srvAllocator_.Allocate();
	depthSrvCpuHandle_ = depthSrvHandle.cpuHandle;
	depthSrvGpuHandle_ = depthSrvHandle.gpuHandle;
	device->CreateShaderResourceView(depthStencilResource.Get(), &depthSrvDesc, depthSrvCpuHandle_);
	depthIsShaderResource_ = false;
}

// オフスクリーンのシーンカラー・法線ターゲットの生成（Roberts Cross アウトラインポストプロセス用）
void Renderer::CreateSceneRenderTargets() {
	float clearColor[4] = { 0.1f, 0.25f, 0.5f, 1.0f };
	float clearNormal[4] = { 0.5f, 0.5f, 1.0f, 1.0f };

	sceneColorTarget_ = CreateRenderTargetTextureResource(device.Get(), clientWidth, clientHeight, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, clearColor);
	sceneNormalTarget_ = CreateRenderTargetTextureResource(device.Get(), clientWidth, clientHeight, DXGI_FORMAT_R8G8B8A8_UNORM, clearNormal);

	D3D12_RENDER_TARGET_VIEW_DESC colorRtvDesc{};
	colorRtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	colorRtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	sceneColorRtvHandle_ = GetCPUDescriptorHandle(rtvAllocator_.GetHeap(), descriptorSizeRTV, 2);
	device->CreateRenderTargetView(sceneColorTarget_.Get(), &colorRtvDesc, sceneColorRtvHandle_);

	D3D12_RENDER_TARGET_VIEW_DESC normalRtvDesc{};
	normalRtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	normalRtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	sceneNormalRtvHandle_ = GetCPUDescriptorHandle(rtvAllocator_.GetHeap(), descriptorSizeRTV, 3);
	device->CreateRenderTargetView(sceneNormalTarget_.Get(), &normalRtvDesc, sceneNormalRtvHandle_);

	D3D12_SHADER_RESOURCE_VIEW_DESC colorSrvDesc{};
	colorSrvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	colorSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	colorSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	colorSrvDesc.Texture2D.MipLevels = 1;
	DescriptorHandle colorSrvHandle = srvAllocator_.Allocate();
	sceneColorSrvGpuHandle_ = colorSrvHandle.gpuHandle;
	device->CreateShaderResourceView(sceneColorTarget_.Get(), &colorSrvDesc, colorSrvHandle.cpuHandle);

	D3D12_SHADER_RESOURCE_VIEW_DESC normalSrvDesc{};
	normalSrvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	normalSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	normalSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	normalSrvDesc.Texture2D.MipLevels = 1;
	DescriptorHandle normalSrvHandle = srvAllocator_.Allocate();
	sceneNormalSrvGpuHandle_ = normalSrvHandle.gpuHandle;
	device->CreateShaderResourceView(sceneNormalTarget_.Get(), &normalSrvDesc, normalSrvHandle.cpuHandle);

	sceneTargetsAreShaderResource_ = false;

	// Constant buffer consumed by RobertsCrossOutline.PS.hlsl (b0).
	outlineParamsResource_ = CreateBufferResource(device.Get(), sizeof(OutlineParams));
	outlineParamsResource_->Map(0, nullptr, reinterpret_cast<void**>(&outlineParamsData_));
	*outlineParamsData_ = OutlineParams{};
	outlineParamsData_->texelSize[0] = 1.0f / static_cast<float>(clientWidth);
	outlineParamsData_->texelSize[1] = 1.0f / static_cast<float>(clientHeight);
}

// フェンスの初期化
void Renderer::InitializeFence() {
	HRESULT hr = device->CreateFence(fenceValue, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
	assert(SUCCEEDED(hr));

	fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	assert(fenceEvent != nullptr);
}

// ビューポート矩形の初期化
void Renderer::InitializeViewport() {
	viewport.Width = static_cast<float>(clientWidth);
	viewport.Height = static_cast<float>(clientHeight);
	viewport.TopLeftX = 0.0f;
	viewport.TopLeftY = 0.0f;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
}

// シザリング矩形の初期化
void Renderer::InitializeScissorRect() {
	scissorRect.left = 0;
	scissorRect.top = 0;
	scissorRect.right = static_cast<LONG>(clientWidth);
	scissorRect.bottom = static_cast<LONG>(clientHeight);
}

// 光源リソースの初期化
void Renderer::InitializeLight() {
	directionalLightResource = CreateBufferResource(device.Get(), sizeof(DirectionalLight));
	directionalLightData = nullptr;
	directionalLightResource->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData));
	directionalLightData->color = { 1.0f, 1.0f, 1.0f ,1.0f };
	directionalLightData->direction = { 0.0f, -1.0f, 0.0f };
	directionalLightData->intensity = 1.0f;
}

// ImGuiの初期化
#ifdef _DEBUG
void Renderer::InitializeImGui() {
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui_ImplWin32_Init(windowManager_->getHwnd());
	DescriptorHandle imguiHandle = srvAllocator_.Allocate();

	ImGui_ImplDX12_Init(
		device.Get(),
		swapChainDesc.BufferCount,
		rtvDesc.Format,
		srvAllocator_.GetHeap(),
		imguiHandle.cpuHandle,
		imguiHandle.gpuHandle
	);
	ImGuiIO& io = ImGui::GetIO();
	io.Fonts->Build();
}
#endif
