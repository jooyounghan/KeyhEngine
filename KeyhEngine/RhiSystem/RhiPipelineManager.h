#pragma once

namespace keyh
{
#pragma region Rules for PipelineManager
	// ResourcePath마다 존재하는 RenderPass에 대한 Pipeline을 불러온다.
	// Binary로 저장된 Pipeline을 불러오거나, Binary가 없으면 Shader를 Compile하고 Pipeline을 생성한다.
	// RenderPass에는 PipelineTemplate이 존재하며,

	// ResourcePath/Pipeline/Binary에 PipelineCache 파일이 존재
	// PipelineCache 파일이 존재하면 Pipeline을 생성할 때 PipelineCache를 사용하여 PipelineObject을 생성한다.
	// 개발 환경에서는 PipelineCache가 없거나, PipelineCache가 오래되었을 경우, PipelineCache를 다시 생성한다.
	// ResourcePath/Pipeline에는 PipelineTemplateRegistry 파일이 존재한다.
	// PipelineTemplateRegistry 파일에는 N개의 PipelineTemplate가 있다.
	// PipelineTemplate는 IRhiPipelineTemplate를 상속받은 GraphicsPipelineTemplate, ComputePipelineTemplate가 존재한다.
	// Graphics 및 Compute PipelineTemplate은 PipelineTemplate으로 변환된다.
	// 둘다 TemplateName을 가지고 있으며, TemplateName이 있을 경우 Material과 연동된다고 보면 된다.

	// 1. PieplineTemplateRegistry를 읽는다.
	// 2. PipelineTemplate에 대해서 PipelineCache를 새로 만들어야하는지 아닌지 확인한다.
	//   2.1 TemplateName이 있을 경우, TemplateChild에 대해서 2번을 수행한다.
	//   2.2 TemplateHandlerGetter를 통해서 TemplateHandler를 가져와서 Compile한다.
	// 3. 새로 만들지 않아도 되는 경우, 바이너리를 읽어서 PipelineCache 가지도록 한다.
	// 4. 새로 만들어야하는 경우, PipelineTemplate을 통해 PipelineCache를 새로 만들고 이를 바이너리로 새로 추출한다.

	// PipelineCache에는 RasterizerState, DepthStencilState, BlendState, InputLayoutState 등의 데이터와 ShaderBytecode를 만들 수 있는 경로를 가지고 있다.

	// Template일 경우 어떻게 처리할 지는 외부에 Delegate 등으로 Template IDxcHandlerGetter 등을 설정하도록 한다.
	// Material에서는 설정해서 Template에 대한 이름을 그룹이름으로 설정해서 N개의 템플릿을 처리한다.

	// PipelineCache를 통해 PipelineObject를 생성한다.
#pragma endregion

	struct PipelineTemplate;

	using PipelineTemplateMap = HashMap<FlyweightStringA, Ptr<PipelineTemplate>>;
	class REFLECTIVE(PipelineTemplateRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(PipelineTemplateRegistry)

	private:
		KEYH_REFLECT_PROPERTY(PropertyName = "PipelineTemplateMap")
		PipelineTemplateMap _pipelineTemplates;

	public:
		inline const PipelineTemplateMap& getPipelineTemplates() { return _pipelineTemplates; }

	public:
		void mergePipelineTemplates(PipelineTemplateRegistry& otherPipelineTemplates);
	};

	DECLARE_DELEGATE(TemplateHandlerGetter, Vector<FlyweightStringA>, const FlyweightStringA&);
	class RhiPipelineManager
	{
	public:
		RhiPipelineManager();
		~RhiPipelineManager();

	private:
		bool					_forceRebuildPipelineCache = false;
		Vector<StaticStringA>	_pipelineDirectoryPaths;

	private:
		PipelineTemplateRegistry _pipelineTemplateRegistry;

	public:
		void initialize();

	private:
		void  updateForceRebuildFlag();

	private:
		void preparePipelineDirectoryPaths();
		void importPipelineTemplateRegistry(const Vector<StaticStringA>& directoryPaths);

	private:
		void importPipelineTemplate(const Vector<StaticStringA>& directoryPaths);

	private:
		DECLARE_DELEGATE_MEMBER(TemplateHandlerGetter, _templateHandlerGetter, setTemplateHandlerGetter);
		
	};
}

#include "generated/RhiPipelineManager.reflect_generated.inl"
