// Copyright (C) 2026 DarkMatter Productions. GPL-3.0-or-later.
#include "src/ui/retained/Runtime.h"
#include "src/ui/jkx/Preview.h"
#include "src/ui/retained/State.h"
#include <json/json.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <fstream>
#include <map>

using namespace openq4::ui;
static unsigned checks=0;
static void Check(bool value,const char* message) {
    ++checks;
    if (!value) { std::fprintf(stderr,"FAIL: %s\n",message); std::exit(1); }
}
static std::string Encode(const Json::Value& value) {
    Json::StreamWriterBuilder writer; writer["indentation"]="";
    return Json::writeString(writer,value);
}
static Json::Value Source() {
    Json::Value source,root,model;
    source["format"]="retained-ui"; source["version"]=1; source["id"]="model-scene-test";
    source["state"]["body"]["type"]="string"; source["state"]["body"]["initial"]="";
    source["state"]["yaw"]["type"]="number"; source["state"]["yaw"]["initial"]=200;
    source["state"]["shown"]["type"]="boolean"; source["state"]["shown"]["initial"]=true;
    root["id"]="root"; root["type"]="group";
    model["id"]="preview"; model["type"]="model";
    auto& properties=model["properties"];
    properties["display"]["type"]="keyword"; properties["display"]["value"]="block";
    for (const auto& [key,value]:std::map<std::string,double>{{"width",320},{"height",200}}) {
        properties[key]["type"]="length"; properties[key]["value"]=value; properties[key]["unit"]="dp";
    }
    auto& scene=model["scene"];
    scene["parts"][0]["model"]["state"]="body";
    scene["parts"][0]["anim"]="idle"; scene["parts"][0]["animClass"]="player_ui_anims";
    scene["parts"][0]["skin"]="skins/marine";
    scene["parts"][1]["model"]="head_ui"; scene["parts"][1]["joint"]="chest"; scene["parts"][1]["skin"]="skins/head";
    scene["parts"][2]["model"]="weapon_machinegun_world"; scene["parts"][2]["joint"]="PST_ATTACHER";
    scene["rotation"].append(0); Json::Value yaw; yaw["state"]="yaw"; scene["rotation"].append(yaw); scene["rotation"].append(0);
    root["children"].append(model); source["root"]=root;
    auto& binding=source["bindings"][0];
    binding["id"]="preview-visible"; binding["node"]="preview"; binding["property"]="display";
    binding["value"]["op"]="select"; binding["value"]["args"][0]["state"]="shown";
    binding["value"]["args"][1]="block"; binding["value"]["args"][2]="none";
    return source;
}
struct ModelHost final:Host {
    struct Call { std::uint64_t lease; ModelScene scene; int width,height; double seconds; };
    std::vector<Call> calls;
    std::vector<std::uint64_t> released;
    std::vector<std::uintptr_t> painted;
    bool modelOrientation=false;
    unsigned composites=0;
    std::uint64_t frame=1;
    bool refuse=false;
	bool						movieMissing	= false;
	std::vector<std::uint64_t>	movies, stopped;

	bool RenderMovie( std::uint64_t owner, const std::string &path, double, std::string &image ) override {
		movies.push_back( owner );
		image = "q4-movie/1";
		return !movieMissing && ( path == "video/preview.roq" || path == "video/jk3/ja01.roq" );
	}

	void ReleaseMovie( std::uint64_t owner ) override {
		stopped.push_back( owner );
	}

	bool ReadFile( const std::string &, std::string & ) override {
		return false;
	}

	std::string Translate( const std::string &text ) override {
		return text;
	}

	bool ReadCVar( const std::string &name, std::size_t, StateValue &value ) override {
		if ( name == "ui_handicap" ) {
			value = 100.0;
			return true;
		}
		if ( name == "ui_createMapView" ) {
			value = 1.0;
			return true;
		}
		if ( name == "ui_tooltips" || name == "ui_retainedSoftFocus" || name == "ui_retainedReducedMotion" ) {
			value = false;
			return true;
		}
		if ( name == "ui_browserView" ) {
			value = 0.0;
			return true;
		}
		if ( name == "sys_lang" ) {
			value = std::string( "english" );
			return true;
		}
		return false;
	}

	void Log( bool, const std::string & ) override {
	}
	std::uintptr_t LoadMaterial(const std::string& name,int& width,int& height) override {
		width = height = 4;
		if ( name.find( "q4-movie/" ) == 0 ) {
			return 17;
		}
		return name.find( "q4-model/" ) == std::string::npos ? 1 : 11;
	}

	void Draw( const std::vector<Vertex> &vertices, const std::vector<int> &, std::uintptr_t material ) override {
		painted.push_back(material);
        if (material==11 && vertices.size()>=4) modelOrientation=vertices[0].v>vertices[2].v;
	}
	std::uint64_t RenderFrame() const override { return frame; }
    bool BeginLayer(std::uint32_t,int,int) override { return true; }
    void CompositeLayer(std::uint32_t,std::uint32_t,float,const Bounds&) override { ++composites; }
    void MaskLayer(std::uint32_t,std::uint32_t,const Bounds&) override {}
    void EndLayer(std::uint32_t) override {}
    FontMetrics GetFontMetrics(const std::string&,int size) override { return {float(size),0,float(size),float(size/2)}; }
    Glyph GetGlyph(const std::string&,int size,std::uint32_t) override { Glyph result; result.advance=float(size/2); return result; }
    bool RenderModelScene(std::uint64_t lease,const ModelScene& scene,int width,int height,double seconds,
        std::string& image,std::string& error) override {
        calls.push_back({lease,scene,width,height,seconds});
        if (refuse) { error="Injected model target failure"; return false; }
        image="q4-model/1"; return true;
    }
    void ReleaseModelScene(std::uint64_t lease) override { released.push_back(lease); }
};
static void SchemaAndTransactions() {
    auto source=Source();
    Document document; std::vector<Diagnostic> diagnostics;
    const bool loaded=document.Load(Encode(source),diagnostics);
    for (const auto& diagnostic:diagnostics) std::fprintf(stderr,"%s: %s\n",diagnostic.pointer.c_str(),diagnostic.message.c_str());
    Check(loaded,"source-bound model, head and weapon validate");
    State state=document.InitialState(); std::string error;
    Check(state.Set({{"body",std::string("player_marine_ui")}},error),"application publishes the selected asset before presentation");
    const auto* node=document.Model().FindNode("preview");
    ModelScene resolved;
    Check(node && node->model && ResolveModelScene(*node->model,state.Variables(),resolved,error),"compiled model scene resolves from canonical state");
    Check(resolved.parts.size()==3 && resolved.parts[1].skin=="skins/head" && resolved.parts[2].joint=="PST_ATTACHER" &&
        resolved.rotation[1]==200 && resolved.lights.size()==1,"body/head skins, attachments, rotation and default light survive parsing");
	Check( resolved.preview.empty( ) && resolved.previewIndex == -1 && !jkx::PreviewCommand( resolved ),
		   "stock model scenes stay on the render window" );
	ModelScene custom	= resolved;
	custom.preview		= "campaign-hilt";
	custom.previewIndex = 4;
	Check( !ValidModelScene( custom, error ), "custom preview rejects attachments" );
	custom.parts.resize( 1 );
	Check( ValidModelScene( custom, error ) && jkx::PreviewCommand( custom ) &&
			   std::string( jkx::PreviewCommand( custom ) ) == "jkCreationPreview",
		   "campaign hilt uses creation" );
	custom.previewIndex = 5;
	Check( !jkx::PreviewCommand( custom ), "campaign rejects the arena red palette" );
	custom.preview = "arena-hilt";
	Check( !jkx::PreviewCommand( custom ), "arena rejects a campaign index" );
	custom.previewIndex = -1;
	Check( jkx::PreviewCommand( custom ) && std::string( jkx::PreviewCommand( custom ) ) == "jkArenaPreview",
		   "arena uses the draft" );
	custom.preview = "jkCreationPreview";
	Check( !jkx::PreviewCommand( custom ), "document cannot select a game command" );
	const auto revision=state.Revision();
    for (const auto& bad:StateValues{{"body",std::string("../outside/model")},{"yaw",400000.0}}) {
        Check(!state.Set({bad},error) && state.Revision()==revision && state.Variables().at("body")==StateValue(std::string("player_marine_ui")),
            "invalid model state refuses the complete transaction");
    }
    Check(state.Set({{"body",std::string("player_strogg_ui")},{"yaw",215.0}},error) &&
        ResolveModelScene(*node->model,state.Variables(),resolved,error) && resolved.rotation[1]==215,
        "valid model and camera edits publish together");
	for ( unsigned which = 0; which < 11; ++which ) {
		auto bad=source;
        auto& preview=bad["root"]["children"][0];
        switch(which) {
			case 8:
				preview[ "scene" ][ "previewIndex" ] = 0;
				break;
			case 9:
				preview[ "scene" ][ "preview" ] = "invalid provider";
				break;
			case 10:
				preview[ "scene" ][ "preview" ] = false;
				break;
			case 0: preview["scene"]["parts"].append(preview["scene"]["parts"][1]); break;
            case 1: preview["scene"]["parts"][0]["model"]=5; break;
            case 2: preview["scene"]["parts"][0]["joint"]="chest"; break;
            case 3: preview["scene"]["fov"]=180; break;
            case 4: preview["scene"]["camera"].append(1); break;
            case 5: preview["scene"]["parts"][1]["model"]="C:/asset"; break;
            case 6: preview["scene"]["outlineWidth"]=7; break;
            case 7: preview["type"]="image"; preview["properties"]["image"]["type"]="image"; preview["properties"]["image"]["value"]=""; break;
        }
        Document rejected;
        Check(!rejected.Load(Encode(bad),diagnostics),"malformed or unbounded scene is rejected, not silently rendered");
	}
}
static void ActualRuntime() {
    ModelHost host;
    Runtime runtime(host); std::vector<Diagnostic> diagnostics;
    Check(runtime.Initialize() && runtime.LoadDocument(Encode(Source()),"models.rui",diagnostics),"model document loads into actual Rml runtime");
    std::string error;
    Check(runtime.SetState({{"body",std::string("player_marine_ui")}},error,.1),"session publishes selected model before first frame");
    Viewport viewport; viewport.width=1280; viewport.height=720;
    Check(runtime.Frame(viewport,.1) && host.calls.size()==1,"visible scene is prepared before first paint");
    const auto first=host.calls.back();
    Check(first.width==320 && first.height==200 && first.lease && first.scene.parts.size()==3,"model target follows the measured box");
    Check(std::find(host.painted.begin(),host.painted.end(),11)!=host.painted.end(),"model uses retained textured geometry");
    Check(host.modelOrientation,"render-target texture coordinates preserve upright model output");
    host.painted.clear(); ++host.frame;
    Check(runtime.Frame(viewport,.2) && host.calls.size()==2 && host.calls.back().lease==first.lease && !host.painted.empty(),
        "animation refreshes one live owner instead of replaying stale pixels");
    Check(runtime.SetState({{"shown",false}},error,.3),"model can be hidden through canonical state");
    Check(runtime.Frame(viewport,.3) && host.calls.size()==2,"hidden scene submits no world view");
    Check(runtime.SetState({{"shown",true},{"body",std::string("player_strogg_ui")}},error,.4),"model can change while hidden");
    viewport.displayScale=2;
    Check(runtime.Frame(viewport,.4) && host.calls.back().width==640 && host.calls.back().height==400 &&
        host.calls.back().scene.parts[0].model=="player_strogg_ui","new asset and projected density reach the same live scene");
    runtime.SetReducedMotion(true,.5);
    Check(runtime.Frame(viewport,.5) && host.calls.back().seconds==0,"reduced motion holds model animation without suppressing state edits");
    host.refuse=true; host.painted.clear(); ++host.frame;
    Check(!runtime.Frame(viewport,.6) && host.painted.empty(),"failed target preparation leaves all UI paint to fallback");
    runtime.CloseDocument();
    Check(host.released==std::vector<std::uint64_t>{first.lease},"document close retires the exact model owner once");
    host.refuse=false;
    Check(runtime.LoadDocument(Encode(Source()),"again.rui",diagnostics) && runtime.Frame(viewport,.7) &&
        host.calls.back().lease!=first.lease,"reopening never reuses a retired model owner");
    runtime.Shutdown();
    Check(host.released.size()==2 && host.released[0]!=host.released[1],"shutdown releases the remaining scene");
}

static void ZoomedPreview() {
    auto source = Source();
    auto &box = source["root"]["children"][0]["properties"];
    box["width"]["value"] = 1350;
    box["height"]["value"] = 1500;
    ModelHost host;
    Runtime runtime(host);
    std::vector<Diagnostic> diagnostics;
    Viewport view;
    view.width = 3840;
    view.height = 2160;
    view.displayScale = 3;
    Check(runtime.Initialize() && runtime.LoadDocument(Encode(source), "zoom.rui", diagnostics) &&
          runtime.Frame(view, .1) && host.calls.size() == 1 && !host.painted.empty(),
          "zoom beyond the target budget keeps the menu visible");
    Check(host.calls.back().width == 1944 && host.calls.back().height == 2160,
          "4K zoom fits the viewport without distorting the model");
    runtime.Shutdown();
}

static void MovieRuntime( ) {
	Json::Value source = Source( );
	auto	   &node   = source[ "root" ][ "children" ][ 0 ];
	node.removeMember( "scene" );
	node[ "type" ]							   = "image";
	node[ "properties" ][ "image" ][ "type" ]  = "image";
	node[ "properties" ][ "image" ][ "value" ] = "video/preview.roq";
	ModelHost				host;
	Runtime					runtime( host );
	std::vector<Diagnostic> diagnostics;
	Check( runtime.Initialize( ) && runtime.LoadDocument( Encode( source ), "movie.rui", diagnostics ),
		   "movie document loads" );
	Viewport view;
	view.width	= 1280;
	view.height = 720;
	std::string error;
	Check( runtime.Frame( view, .1 ) && host.movies.size( ) == 1, "movie opens on first visible paint" );
	Check( std::find( host.painted.begin( ), host.painted.end( ), 17 ) != host.painted.end( ),
		   "movie material reaches RmlUi geometry" );
	const auto lease  = host.movies[ 0 ];
	view.displayScale = 2;
	Check( runtime.Frame( view, .2 ) && host.movies.size( ) == 2 && host.movies.back( ) == lease,
		   "resize retains movie clock" );
	Check( runtime.SetState( { { "shown", false } }, error, .3 ) && runtime.Frame( view, .3 ) &&
			   host.stopped.size( ) == 1 && host.stopped[ 0 ] == lease,
		   "hidden movie releases decoder" );
	host.movieMissing = true;
	Check( runtime.SetState( { { "shown", true } }, error, .4 ) && runtime.Frame( view, .4 ) &&
			   runtime.Frame( view, .5 ) && host.movies.size( ) == 3 && host.stopped.size( ) == 2,
		   "failed movie is released without repeated opens" );
	host.movieMissing = false;
	Check( runtime.SetState( { { "shown", false } }, error, .6 ) && runtime.Frame( view, .6 ) &&
			   runtime.SetState( { { "shown", true } }, error, .7 ) && runtime.Frame( view, .7 ) &&
			   host.movies.size( ) == 4,
		   "show reopens with a fresh owner" );
	runtime.CloseDocument( );
	Check( host.stopped.size( ) == 3 && host.stopped.back( ) == host.movies.back( ), "movie closes with document" );
}

static void ClassicRuntime( const char *path ) {
	std::ifstream			input( path, std::ios::binary );
	const std::string		source( ( std::istreambuf_iterator<char>( input ) ), std::istreambuf_iterator<char>( ) );
	ModelHost				host;
	Runtime					runtime( host );
	std::vector<Diagnostic> diagnostics;
	const bool				loaded = runtime.Initialize( ) && runtime.LoadDocument( source, path, diagnostics );
	for ( const Diagnostic &d : diagnostics ) {
		std::fprintf( stderr, "%s %s: %s\n", path, d.pointer.c_str( ), d.message.c_str( ) );
	}
	Check( loaded, "Classic RmlUi document loads" );
	if ( loaded && std::string( path ).ends_with( "settings.rui" ) ) {
		Viewport view;
		view.width	= 1280;
		view.height = 720;
		std::string error;
		Check( runtime.SetState( { { "jk.setup", 2.0 }, { "jk.mix", true }, { "audio.volume", 150.0 } }, error, .1 ) &&
				   runtime.Frame( view, .1 ),
			   "Outcast mixer preserves native gain" );
		Check( runtime.SetState( { { "jk.setup", 3.0 }, { "audio.eax", true }, { "audio.music", 25.0 } }, error, .2 ) &&
				   runtime.Frame( view, .2 ),
			   "Academy mixer switches frame and EAX logo" );
		Check( runtime.SetState(
				   { { "jk.options", true }, { "jk.mix", false }, { "jk.choice55", 3.0 }, { "jk.censored", true } },
				   error, .25 ) &&
				   runtime.Frame( view, .25 ),
			   "Academy censored Game Options with four footstep levels" );
		Check(
			runtime.SetState( { { "jk.setup", 2.0 }, { "jk.choice47", 1.0 }, { "jk.censored", false } }, error, .27 ) &&
				runtime.Frame( view, .27 ),
			"Outcast Game Options with saber camera" );
		Check( runtime.SetState( { { "jk.options", false }, { "jk.video2", true } }, error, .28 ) &&
				   runtime.Frame( view, .28 ),
			   "Outcast More Video retains section selection" );
		Check( !runtime.FocusControl( "jk2-setup-video2-40", .2801 ) &&
				   runtime.SetState( { { "jk.filterAvailable", true } }, error, .2802 ) &&
				   runtime.Frame( view, .2802 ) && runtime.FocusControl( "jk2-setup-video2-40", .2803 ),
			   "Outcast filter capability controls focus traversal" );
		Check(
			runtime.SetState( { { "jk.setup", 3.0 }, { "jk.choice43", 1.0 }, { "jk.arena", false } }, error, .281 ) &&
				runtime.Frame( view, .281 ) && runtime.FocusControl( "jk3-setup-video2-43", .282 ),
			"Academy campaign exposes flare switch" );
		Runtime::EventEffects flareInput;
		Check( runtime.RunEvent( "onRightClick::jk3-setup-video2-43", .283, flareInput, error ) &&
				   std::get<double>( runtime.GetState( ).at( "jk.option" ) ) == -43,
			   "flare right click cycles backwards" );
		Check( runtime.SetState( { { "jk.arena", true } }, error, .284 ) && runtime.Frame( view, .284 ) &&
				   runtime.FocusControl( "jk3-setup-video2-43", .285 ) &&
				   runtime.FocusControl( "jk3-setup-video2-39", .286 ),
			   "JAMP setup exposes flares and wall marks together" );
		Check( runtime.FocusControl( "jk3-setup-video2-40", .2861 ) &&
				   runtime.SetState( { { "jk.filterAvailable", false } }, error, .2862 ) &&
				   runtime.Frame( view, .2862 ) && !runtime.FocusControl( "jk3-setup-video2-40", .2863 ),
			   "Academy disables the arena filter without renderer support" );
		Check( runtime.SetState( { { "jk.arena", false }, { "jk.setup", 2.0 } }, error, .287 ) &&
				   runtime.Frame( view, .287 ),
			   "restore Outcast setup before reset" );
		Check( runtime.SetState( { { "jk.reset", true } }, error, .29 ) && runtime.Frame( view, .29 ),
			   "Defaults takes section selection over More Video" );
		Check( runtime.SetState( { { "jk.setup", 0.0 }, { "jk.reset", false }, { "jk.video2", false } }, error, .3 ) &&
				   runtime.Frame( view, .3 ),
			   "Return to native settings" );
	}
	if ( loaded && std::string( path ).ends_with( "joingame.rui" ) ) {
		Viewport view;
		view.width	= 1280;
		view.height = 720;
		std::string			  error;
		Runtime::EventEffects effects;
		Check( runtime.SetState( { { "join.info.available", true },
								   { "join.info.academy", false },
								   { "join.info.label0", std::string( "Server" ) } },
								 error, .1 ) &&
				   runtime.Frame( view, .1 ),
			   "Outcast browser presents selected server" );
		for ( int i = 0; i < 3; ++i ) {
			const char *const previous[] = { "joinSourceFavorites", "joinSourceInternet", "joinSourceLan" };
			Check( runtime.SetState( { { "join.source", static_cast<double>( i ) } }, error, .11 ) &&
					   runtime.RunEvent( "onRightClick::arena-source", .11, effects, error ) &&
					   effects.actions.size( ) == 1 && effects.actions.front( ).action == previous[ i ],
				   "Source wraps backwards without connecting" );
		}
		Check( runtime.RunEvent( "onRightClick::arena-mod", .115, effects, error ) && effects.actions.size( ) == 1 &&
				   effects.actions.front( ).action == "joinModPrevious",
			   "Right click requests previous mod" );
		const bool shown = runtime.RunEvent( "joinInfoShow", .12, effects, error );
		Check( shown, shown ? "Outcast requests server information" : error.c_str( ) );
		Check( runtime.Frame( view, .12 ), "Outcast server information renders" );
		Check( std::get<bool>( runtime.GetState( ).at( "join.info.open" ) ), "Outcast server information popup" );
		Check( runtime.SetState( { { "join.info.academy", true } }, error, .2 ) && runtime.Frame( view, .2 ) &&
				   runtime.RunEvent( "joinInfoBack", .22, effects, error ) && effects.actions.size( ) == 1,
			   "Academy server information uses its Escape handler" );
		Check( runtime.RunEvent( "joinInfoHide", .25, effects, error ) && effects.actions.empty( ) &&
				   !std::get<bool>( runtime.GetState( ).at( "join.info.open" ) ),
			   "Stale server dismissal stays silent" );
		Check( runtime.RunEvent( "joinPasswordShow", .3, effects, error ) && runtime.Frame( view, .3 ) &&
				   runtime.RunEvent( "joinPasswordBack", .32, effects, error ) && effects.actions.size( ) == 1 &&
				   runtime.RunEvent( "joinPasswordClear", .34, effects, error ) &&
				   !std::get<bool>( runtime.GetState( ).at( "join.password.open" ) ),
			   "Academy masked entry and cancellation" );
		Check( runtime.SetState( { { "join.classic", true } }, error, .4 ) &&
				   runtime.RunEvent( "joinFavoriteShow", .4, effects, error ) && runtime.Frame( view, .4 ) &&
				   runtime.RunEvent( "joinFavoriteBack", .42, effects, error ) && effects.actions.size( ) == 1 &&
				   runtime.RunEvent( "joinFavoriteDismiss", .44, effects, error ) &&
				   !std::get<bool>( runtime.GetState( ).at( "join.newFavorite.open" ) ),
			   "Academy favorite address and cancellation" );
		Check( runtime.SetState( { { "join.info.academy", false } }, error, .5 ) &&
				   runtime.RunEvent( "joinFavoriteShow", .5, effects, error ) && runtime.Frame( view, .5 ) &&
				   runtime.RunEvent( "joinFavoriteEntered", .52, effects, error ) && effects.actions.size( ) == 1,
			   "Outcast favorite entry submits once" );
		Bounds summary;
		Check( runtime.SetState( { { "join.lookup.summary", std::string( "1 server" ) } }, error, .53 ) &&
				   runtime.RunEvent( "joinFavoriteDismiss", .53, effects, error ) &&
				   runtime.RunEvent( "joinLookupShow", .54, effects, error ) && runtime.Frame( view, .54 ) &&
				   runtime.GetBounds( "lookup-total", summary ) &&
				   runtime.SetState( { { "join.info.academy", true } }, error, .545 ) && runtime.Frame( view, .545 ) &&
				   runtime.GetBounds( "lookup-summary", summary ) && summary.width == 585 &&
				   runtime.RunEvent( "lookupChoose0", .55, effects, error ) && effects.actions.size( ) == 1 &&
				   runtime.RunEvent( "joinLookupBack", .56, effects, error ) && effects.actions.size( ) == 1 &&
				   runtime.RunEvent( "joinLookupHide", .57, effects, error ) &&
				   runtime.SetState( { { "join.info.academy", false } }, error, .58 ),
			   "Find player selection and cancellation" );
		Bounds first;
		Bounds next;
		Check( runtime.SetState( { { "join.browser.label0", std::string( "Servers" ) }, { "join.count", 12.0 } }, error,
								 .6 ) &&
				   runtime.Frame( view, .6 ) && runtime.GetBounds( "server-0-classic", first ) &&
				   runtime.GetBounds( "server-1-classic", next ) && next.y - first.y == 30.0f,
			   "Outcast browser has twenty-unit rows" );
		Check( runtime.SetState( { { "join.info.academy", true } }, error, .7 ) && runtime.Frame( view, .7 ) &&
				   runtime.GetBounds( "server-0-classic", first ) && runtime.GetBounds( "server-1-classic", next ) &&
				   next.y - first.y == 39.0f,
			   "Academy browser has twenty-six-unit rows" );
		Check( runtime.RunEvent( "joinFocus1", .8, effects, error ) && runtime.Frame( view, .8 ) &&
				   runtime.FocusedControl( ) == "server-1-classic" &&
				   runtime.RunEvent( "arenaExtended", .9, effects, error ) && runtime.Frame( view, .9 ) &&
				   std::get<bool>( runtime.GetState( ).at( "join.extended" ) ) &&
				   runtime.RunEvent( "onBack", 1.0, effects, error ) && runtime.Frame( view, 1.0 ) &&
				   !std::get<bool>( runtime.GetState( ).at( "join.extended" ) ),
			   "Browser selection focus and extended view return" );
	}
	if ( loaded && std::string( path ).ends_with( "loadgame.rui" ) ) {
		Viewport view;
		view.width	= 1280;
		view.height = 720;
		std::string			  error;
		Runtime::EventEffects effects;
		Check( runtime.SetState( { { "jk.load", 2.0 }, { "jk.logo", std::string( "fixture.lwo" ) } }, error, .1 ) &&
				   runtime.Frame( view, .1 ) && host.calls.size( ) == 1 && host.calls.back( ).scene.rotationSpeed == 3,
			   "Outcast empty load page" );
		const auto feeder = [ & ]( float x, float y, double time ) {
			Bounds	   list, scroll, shot, caption;
			const auto at = []( const Bounds &item, float left, float top ) {
				return std::abs( item.x - 160 - 1.5f * left ) <= .5f && std::abs( item.y - 1.5f * top ) <= .5f;
			};
			Check( runtime.GetBounds( "jk-list", list ) && at( list, x, y ) &&
					   runtime.GetBounds( "jk-scroll", scroll ) && at( scroll, x + ( x == 41 ? 343 : 268 ), y + 1 ) &&
					   runtime.GetBounds( "jk-shot", shot ) && at( shot, 436, y ) &&
					   std::abs( shot.width - 270 ) <= .5f && std::abs( shot.height - 202.5f ) <= .5f &&
					   runtime.GetBounds( "jk-shot-map", caption ) && at( caption, 436, y + 135 ),
				   "Classic load list, scrollbar and ownerdraw honor the item border" );
			const auto hover = [ & ]( float left, float top, bool inside ) {
				time += .004;
				runtime.PointerMove( left, top, time );
				Check( runtime.Frame( view, time ) &&
						   ( std::get<double>( runtime.GetState( ).at( "jk.hint" ) ) == 9 ) == inside,
					   "Load feeder includes rows, blank space and scrollbar, excluding the preview" );
			};
			hover( list.x + 10, list.y + 10, true );
			hover( list.x + 10, list.y + 34, true );
			hover( list.x + 10, list.y + 85, true );
			hover( scroll.x + 10, scroll.y + 30, true );
			hover( shot.x + 10, shot.y + 10, false );
		};
		feeder( 146, 191, .1 );
		const auto emblemFrames = host.calls.size( );
		Check( runtime.RunEvent( "jk2-load-controls", .15, effects, error ) && effects.actions.size( ) == 1 &&
				   std::get<std::string>( runtime.GetState( ).at( "jk.route" ) ) == "controls",
			   "Outcast load controls route" );
		Check( runtime.SetState( { { "jk.load", 3.0 },
								   { "load.count", 2.0 },
								   { "load.selected", 0.0 },
								   { "load.row0.name", std::string( "Save" ) },
								   { "browser.generation", 73.0 } },
								 error, .2 ) &&
				   runtime.Frame( view, .2 ) && host.calls.size( ) == emblemFrames,
			   "Academy populated load page releases the Outcast emblem" );
		feeder( 41, 201, .2 );
		Check( runtime.RunEvent( "loadRow1", .25, effects, error ) && effects.actions.size( ) == 1 &&
				   std::get<double>( runtime.GetState( ).at( "load.pick" ) ) == 1,
			   "Classic row requests selection" );
		Check( runtime.SetState( { { "load.selected", 1.0 } }, error, .26 ) &&
				   runtime.RunEvent( "onFirstClick::jk-slot-1", .27, effects, error ) && effects.actions.size( ) == 1 &&
				   effects.actions.front( ).action == "select",
			   "A selected save still waits for the second pointer click" );
		Check( runtime.RunEvent( "loadRow1", .28, effects, error ) && effects.actions.size( ) == 1 &&
				   effects.actions.front( ).action == "save",
			   "Repeat click or keyboard activation loads the selected save" );
		const auto pageEdge = [ & ]( bool older, double time ) {
			Check( runtime.SetState( { { "load.count", 66.0 }, { "load.first", older ? 0.0 : 64.0 } }, error, time ) &&
					   runtime.Frame( view, time ) &&
					   runtime.RunEvent( older ? "jkFocus63" : "jkFocus0", time, effects, error ) &&
					   runtime.Frame( view, time ),
				   "Focus Classic feeder edge" );
			const MenuInput key = older ? MenuInput::PageDown : MenuInput::PageUp;
			runtime.MenuAction( key, true, time );
			runtime.MenuAction( key, false, time );
			const auto gestures = runtime.TakeGestureEvents( );
			Check( gestures.size( ) == 1 && runtime.RunEvent( gestures.front( ), time, effects, error ) &&
					   effects.actions.size( ) == 1 &&
					   effects.actions.front( ).action == ( older ? "older" : "newer" ) &&
					   std::get<double>( runtime.GetState( ).at( "load.selected" ) ) == 1,
				   "Page keys request an adjacent data window without selecting another save" );
		};
		pageEdge( true, .285 );
		pageEdge( false, .29 );
		Check( runtime.RunEvent( "deleteRequested", .3, effects, error ) && effects.actions.empty( ) &&
				   std::get<double>( runtime.GetState( ).at( "load.deleteGeneration" ) ) == 73,
			   "Classic deletion first confirms guarded generation" );
		Check( runtime.RunEvent( "deleteModalHide", .4, effects, error ) &&
				   runtime.SetState( { { "jk.load", 0.0 } }, error, .5 ) && runtime.Frame( view, .5 ),
			   "Stock browser reused after confirmation" );
	}
	if ( std::string( path ).ends_with( "singleplayer.rui" ) ) {
		Viewport view;
		view.width	= 1280;
		view.height = 720;
		std::string			  error;
		Runtime::EventEffects effects;
		Check( runtime.SetState( { { "jk.both", true }, { "jk.academy", true } }, error, .1 ) &&
				   runtime.Frame( view, .1 ) && host.movies.empty( ),
			   "Campaign preview waits for the Academy main screen" );
		const bool show	 = runtime.RunEvent( "jkShow", .2, effects, error );
		const bool frame = runtime.Frame( view, .2 );
		Check( show && frame && host.movies.size( ) == 1 && std::get<bool>( runtime.GetState( ).at( "jk.home" ) ),
			   "Academy main menu uses the JA01 preview" );
		Check( runtime.FocusControl( "jk3-main-settings", .2005 ) && runtime.Frame( view, .2005 ) &&
				   std::get<double>( runtime.GetState( ).at( "summary.section" ) ) == 5,
			   "Setup selects the Academy configuration hint" );
		Check( runtime.RunEvent( "jk-newGame", .201, effects, error ) && effects.actions.size( ) == 1 &&
				   std::get<std::string>( runtime.GetState( ).at( "jk.route" ) ) == "firstRank" &&
				   !std::get<bool>( runtime.GetState( ).at( "jk.home" ) ) &&
				   runtime.RunEvent( "jk-home", .202, effects, error ) &&
				   std::get<bool>( runtime.GetState( ).at( "jk.home" ) ) &&
				   runtime.RunEvent( "jk-newGame", .203, effects, error ) && runtime.Frame( view, .204 ),
			   "New Game enters ranks and Back restores the main menu" );
		Check( runtime.RunEvent( "jk3Rank3", .21, effects, error ) && effects.actions.size( ) == 1 &&
				   std::get<double>( runtime.GetState( ).at( "jk.rank" ) ) == 3 &&
				   std::get<std::string>( runtime.GetState( ).at( "jk.route" ) ) == "rank",
			   "Master selects rank and requests the authored cue" );
		Check( runtime.FocusControl( "jk3-rank1", .212 ) && runtime.Frame( view, .212 ) &&
				   std::get<double>( runtime.GetState( ).at( "summary.section" ) ) == 8 &&
				   std::get<double>( runtime.GetState( ).at( "jk.rank" ) ) == 3,
			   "Jedi focus updates help without changing the Master selection" );
		Check( runtime.RunEvent( "jk-controls", .22, effects, error ) && effects.actions.size( ) == 1 &&
				   std::get<std::string>( runtime.GetState( ).at( "jk.route" ) ) == "controls",
			   "Classic controls row requests controls" );
		Check( host.movies.size( ) == 4 && host.stopped.empty( ) && host.movies.front( ) == host.movies.back( ),
			   "Academy rank transition retains the main JA01 decoder" );
		for ( int step = 1; step < 14; ++step ) {
			Check( runtime.Frame( view, .212 + .011 * step ), "Advance one preview paint" );
		}
		Check( std::get<bool>( runtime.GetState( ).at( "jk.preview" ) ) && host.stopped.empty( ),
			   "Fourteen steps retain the preview" );
		Check( runtime.Frame( view, .36 ) && runtime.Frame( view, .37 ) &&
				   !std::get<bool>( runtime.GetState( ).at( "jk.preview" ) ) && host.stopped.size( ) == 1 &&
				   host.stopped.back( ) == host.movies.back( ),
			   "Academy closes the preview after the fifteen ten-millisecond steps" );
		const size_t rankFrames = host.movies.size( );
		Check( runtime.RunEvent( "jkOutcast", .38, effects, error ) && runtime.Frame( view, .38 ) &&
				   host.stopped.size( ) == 1 && host.stopped.back( ) == host.movies.back( ),
			   "Switching to Outcast releases the movie" );
		Check( runtime.RunEvent( "jk-loadGame", .39, effects, error ) && effects.actions.size( ) == 1 &&
				   std::get<std::string>( runtime.GetState( ).at( "jk.route" ) ) == "loadGame",
			   "Outcast load row requests the saved-game page" );
		Check( runtime.RunEvent( "jkAcademy", .4, effects, error ) && runtime.Frame( view, .4 ) &&
				   host.movies.size( ) == rankFrames && host.stopped.size( ) == 1 &&
				   !std::get<bool>( runtime.GetState( ).at( "jk.preview" ) ),
			   "Returning directly to difficulty skips the first-run movie" );
		Check( runtime.RunEvent( "jkHide", .5, effects, error ) && runtime.Frame( view, .5 ) &&
				   host.stopped.size( ) == 1 && host.stopped.back( ) == host.movies.back( ),
			   "Leaving campaign selection releases the movie" );
		Check( runtime.RunEvent( "jkShow", .51, effects, error ) && runtime.Frame( view, .51 ) &&
				   host.movies.size( ) == rankFrames + 1 && host.movies.front( ) != host.movies.back( ),
			   "Reopening after a completed transition restores the full movie rectangle" );
		Check( runtime.RunEvent( "jk-newGame", .52, effects, error ) && runtime.Frame( view, .57 ) &&
				   runtime.RunEvent( "jk-home", .58, effects, error ) && runtime.Frame( view, .59 ) &&
				   host.movies.size( ) == rankFrames + 3 && host.movies[ rankFrames ] == host.movies.back( ) &&
				   host.stopped.size( ) == 1,
			   "Back during the shrink restores the main movie without restarting it" );
		Check( runtime.RunEvent( "jkOutcast", .592, effects, error ) && runtime.Frame( view, .592 ) &&
				   host.stopped.size( ) == 2 && host.stopped.back( ) == host.movies.back( ) &&
				   runtime.RunEvent( "jkHide", .594, effects, error ) && runtime.Frame( view, .594 ),
			   "Switching title releases the visible Academy movie once" );
		Check( runtime.SetState( { { "jk.open", true },
								   { "jk.stage", 1.0 },
								   { "jk.academy", true },
								   { "jk.tint1", .4 },
								   { "jk.body", std::string( "jedi_tf_model" ) },
								   { "jk.skin", std::string( "jk3/jedi_tf/head_a1_torso_a1_lower_a1" ) } },
								 error, .6 ) &&
				   runtime.Frame( view, .6 ) && host.calls.size( ) == 1 && host.calls.back( ).scene.tint[ 1 ] == .4 &&
				   host.calls.back( ).scene.rotationSpeed == 50 &&
				   host.calls.back( ).scene.parts[ 0 ].animation == "BOTH_WALK1",
			   "Jaden preview uses the selected tint and walk animation" );
		const int bodyWidth = host.calls.back( ).width;
		Check( !runtime.FocusControl( "jaden-right", .601 ), "A short skin list hides its arrows" );
		Check( runtime.RunEvent( "onRightClick::jaden-species", .602, effects, error ) &&
				   std::get<double>( runtime.GetState( ).at( "jk.option" ) ) == -1 && effects.actions.size( ) == 1,
			   "Secondary click requests the previous species" );
		Check( runtime.FocusControl( "jaden-tab0", .605 ) && runtime.RunEvent( "jaden-tab0", .61, effects, error ) &&
				   runtime.Frame( view, .66 ) && std::get<double>( runtime.GetState( ).at( "summary.section" ) ) == 9 &&
				   host.calls.back( ).width > bodyWidth,
			   "Head zooms into the animated Jaden preview" );
		const int zoomWidth = host.calls.back( ).width;
		Check( runtime.SetState( { { "jk.scrollable", true }, { "jk.thumb", 288.0 } }, error, .66 ) &&
				   runtime.FocusControl( "jaden-left", .66 ) && runtime.RunEvent( "jaden-left", .66, effects, error ) &&
				   std::get<double>( runtime.GetState( ).at( "jk.option" ) ) == -1,
			   "Horizontal skin list scrolls toward earlier choices" );
		Check( runtime.FocusControl( "jk3-jaden-exit", .66 ) && runtime.RunEvent( "jaden-tab2", .66, effects, error ) &&
				   runtime.Frame( view, .69 ) && std::get<double>( runtime.GetState( ).at( "summary.section" ) ) == 6 &&
				   host.calls.back( ).width < zoomWidth && host.calls.back( ).width > bodyWidth,
			   "Lower selection reverses a partial head zoom from its current size" );
		Check( runtime.RunEvent( "jaden-next", .7, effects, error ) && effects.actions.size( ) == 1,
			   "Character confirmation asks the session to advance" );
		Check(
			runtime.SetState(
				{ { "jk.stage", 2.0 }, { "jk.blade", 3.0 }, { "jk.hiltModel", std::string( "sab_single_1_model" ) } },
				error, .8 ) &&
				runtime.Frame( view, .8 ) && host.calls.back( ).scene.parts[ 0 ].model == "sab_single_1_model" &&
				host.calls.back( ).scene.previewIndex == 3 && host.calls.size( ) == 4 &&
				host.calls.front( ).lease != host.calls.back( ).lease,
			"The hilt stage replaces the character with its own preview" );
		Check( runtime.RunEvent( "onRightClick::weapon-cycle", .82, effects, error ) &&
				   std::get<double>( runtime.GetState( ).at( "jk.option" ) ) == -1 && effects.actions.size( ) == 1,
			   "Secondary click requests the previous hilt" );
		Check( runtime.FocusControl( "weapon-begin", .84 ) && runtime.SetState( { { "jk.blade", 4.0 } }, error, .85 ) &&
				   runtime.Frame( view, .85 ) &&
				   std::get<double>( runtime.GetState( ).at( "summary.section" ) ) == 10 && host.calls.size( ) == 5 &&
				   host.calls.back( ).scene.previewIndex == 4 && host.calls.back( ).lease == host.calls[ 3 ].lease,
			   "Blade color changes retain the same hilt scene" );
		Check( !runtime.SetState( { { "jk.blade", 5.0 } }, error, .86 ),
			   "Reject colors outside the five campaign options" );
		error.clear( );
		Check( runtime.RunEvent( "jkSaberEscape", .88, effects, error ) && effects.actions.size( ) == 1,
			   "Saber Escape requests a preference write before returning" );
		Check( runtime.RunEvent( "weapon-back", .9, effects, error ) && effects.actions.size( ) == 1,
			   "Back from saber selection routes through the session" );
		Check( runtime.RunEvent( "jkHide", 1, effects, error ) && runtime.Frame( view, 1 ) && host.calls.size( ) == 5,
			   "Closing creation stops both previews" );
		Check( runtime.SetState(
				   { { "jk.logo", std::string( "fixture.lwo" ) }, { "jk.stage", 0.0 }, { "jk.academy", false } }, error,
				   1.1 ) &&
				   runtime.RunEvent( "jkShow", 1.2, effects, error ) && runtime.Frame( view, 1.2 ) &&
				   host.calls.size( ) == 6 && host.calls.back( ).scene.rotationSpeed == 3 &&
				   host.calls.back( ).scene.parts[ 0 ].model == "fixture.lwo",
			   "Outcast binds its converted rotating emblem" );
		Check( runtime.RunEvent( "jkQuitShow", 1.3, effects, error ) && runtime.Frame( view, 1.3 ) &&
				   host.calls.size( ) == 7 && runtime.RunEvent( "jk-stay", 1.4, effects, error ) &&
				   std::get<std::string>( runtime.GetState( ).at( "jk.route" ) ) == "stay" &&
				   runtime.RunEvent( "jkQuitHide", 1.5, effects, error ) && runtime.Frame( view, 1.5 ) &&
				   host.calls.size( ) == 8 && std::get<bool>( runtime.GetState( ).at( "jk.home" ) ),
			   "Declining quit restores the Outcast main menu and emblem" );
		runtime.CloseDocument( );
		Check( host.released.size( ) == 4 && host.calls.size( ) == 8 &&
				   host.calls[ 5 ].lease == host.calls[ 7 ].lease && host.calls[ 6 ].lease != host.calls[ 5 ].lease,
			   "Returning reuses the main emblem and closes four distinct preview leases" );
		for ( const ModelHost::Call &call : host.calls ) {
			Check( std::count( host.released.begin( ), host.released.end( ), call.lease ) == 1,
				   "Release each preview lease exactly once" );
		}
		return;
	}
	if ( std::string( path ).ends_with( "multiplayer.rui" ) ) {
		Viewport view;
		view.width	= 1280;
		view.height = 720;
		std::string error;
		const auto	at = [ & ]( const char *id, float x, float y ) {
			Bounds box;
			return runtime.GetBounds( id, box ) && box.width > 0 && box.height > 0 &&
				   std::abs( box.x - ( 160.0f + 1.5f * x ) ) <= 0.5f && std::abs( box.y - 1.5f * y ) <= 0.5f;
		};
		Check( runtime.SetState( { { "play.classic", true }, { "play.academy", false }, { "play.page", -2.0 } }, error,
								 .04 ) &&
				   runtime.Frame( view, .04 ) && at( "play-home", 115, 115 ) && at( "play-rules", 245, 115 ) &&
				   !runtime.CanActivateControl( "play-join", .04 ),
			   "Outcast arena title owns the twin saber navigation" );
		Check( runtime.SetState( { { "play.academy", true } }, error, .06 ) && runtime.Frame( view, .06 ) &&
				   at( "play-front-main_ring", 193, 145 ) && at( "arena-intro", 200, 144 ) &&
				   at( "play-front-play", 36, 212 ) && at( "play-front-profile", 36, 310 ) &&
				   at( "play-front-controls", 441, 212 ) && at( "play-front-setup", 456, 310 ) &&
				   !runtime.CanActivateControl( "play-home", .06 ) && !runtime.CanActivateControl( "play-solo", .06 ),
			   "Academy arena title keeps the video behind four side actions" );
		Check( runtime.SetState( { { "play.page", -1.0 }, { "play.academy", false } }, error, .1 ) &&
				   runtime.Frame( view, .1 ) && at( "play-join", 275, 210 ) && at( "play-create", 275, 270 ) &&
				   !runtime.CanActivateControl( "play-solo", .1 ),
			   "Outcast Play menu uses three centered actions" );
		Check( runtime.SetState( { { "play.academy", true } }, error, .2 ) && runtime.Frame( view, .2 ) &&
				   at( "play-solo", 225, 191 ) && at( "play-join", 225, 226 ) && at( "play-rules", 225, 331 ),
			   "Academy Play menu uses Solo, Join and Rules positions" );
		Check( runtime.SetState( { { "play.page", 2.0 }, { "play.row0", std::string( "Jump" ) } }, error, .3 ) &&
				   runtime.Frame( view, .3 ) && at( "play-rule2-0", 40, 185 ) &&
				   !runtime.CanActivateControl( "play-join", .3 ),
			   "Rules replaces Play with the authored Force list" );
		Check( runtime.SetState( { { "play.page", 5.0 },
								   { "play.stance", 2.0 },
								   { "play.body", std::string( "jedi_tf_model" ) },
								   { "play.anim", std::string( "BOTH_ROLL_F" ) },
								   { "play.skin", std::string( "jk3/jedi_tf/head_a1_torso_a1_lower_a1" ) } },
								 error, .35 ) &&
				   runtime.Frame( view, .35 ) && at( "play-character-frame", 285, 38 ) &&
				   at( "play-stance2", 25, 77 ) && !runtime.CanActivateControl( "play-rule2-0", .35 ),
			   "Moves replaces the Force list with the Academy character and stance panels" );
		Check( runtime.SetState( { { "play.page", 6.0 },
								   { "demos.count", 65.0 },
								   { "demos.row0.name", std::string( "recording" ) },
								   { "demos.canPlay", true } },
								 error, .36 ) &&
				   runtime.Frame( view, .36 ) && at( "play-recordings", 40, 183 ) && at( "play-demo-play", 245, 390 ) &&
				   runtime.CanActivateControl( "play-older", .36 ) && !runtime.CanActivateControl( "play-newer", .36 ),
			   "Academy demos use the original list, playback and native paging" );
		Check( runtime.SetState( { { "play.academy", false }, { "demos.count", 0.0 }, { "demos.canPlay", false } },
								 error, .37 ) &&
				   runtime.Frame( view, .37 ) && at( "play-recordings", 190, 171 ) &&
				   at( "play-demo-play", 300, 398 ) && !runtime.CanActivateControl( "play-demo-play", .37 ) &&
				   !runtime.CanActivateControl( "play-recording0", .37 ),
			   "Outcast empty demos keep the frame and disable playback" );
		Check( runtime.SetState( { { "play.academy", true },
								   { "play.page", 7.0 },
								   { "jk.head0", std::string( "q4-decl/jk3/portraits/alora/default" ) } },
								 error, .38 ) &&
				   runtime.Frame( view, .38 ) && at( "roster-cell0", 31, 225 ) && at( "roster-custom", 480, 280 ) &&
				   at( "play-apply-profile", 455, 444 ),
			   "Academy Profile exposes portraits, customization and apply" );
		Check( runtime.SetState( { { "jk.stage", 1.0 },
								   { "jk.body", std::string( "jedi_tf_model" ) },
								   { "jk.skin", std::string( "jk3/jedi_tf/head_a1_torso_a1_lower_a1" ) } },
								 error, .385 ) &&
				   runtime.Frame( view, .385 ) && at( "jaden-species", 176, 92 ) &&
				   !runtime.CanActivateControl( "roster-custom", .385 ),
			   "Academy customization takes focus from the roster" );
		Check( runtime.SetState(
				   { { "jk.stage", 2.0 }, { "jk.hiltModel", std::string( "single_1" ) }, { "jk.category", 4.0 } },
				   error, .39 ) &&
				   runtime.Frame( view, .39 ) && at( "weapon-mode0", 32, 132 ) && at( "weapon-hand2-blue", 446, 170 ),
			   "Dual saber setup owns both blade palettes" );
		Check( at( "play-weapon-play", 7, 16 ) && at( "play-weapon-exit", 59, 444 ) &&
				   at( "weapon-hand1-scroll", 383, 96 ) && at( "weapon-hand2-scroll", 383, 166 ),
			   "Arena saber frame uses retail tabs and independent dual hilt rails" );
		Runtime::EventEffects effects;
		const bool narrowed = runtime.RunEvent( "weapon-mode0", .391, effects, error ) && runtime.Frame( view, .392 );
		Check( narrowed, narrowed ? "Single saber narrows the color frame" : error.c_str( ) );
		const bool widened = runtime.RunEvent( "weapon-mode1", .393, effects, error ) && runtime.Frame( view, .394 );
		Check( widened, widened ? "Dual sabers retarget the active color frame" : error.c_str( ) );
		Check( runtime.SetState( { { "jk.category", 5.0 } }, error, .395 ) && runtime.Frame( view, .395 ) &&
				   !runtime.CanActivateControl( "weapon-hand2-blue", .395 ) && at( "weapon-apply", 455, 444 ),
			   "Staff selection retires the second hilt" );
		Check( runtime.SetState( { { "jk.stage", 0.0 } }, error, .399 ), "Return from saber setup" );
		Check( runtime.SetState( { { "play.academy", true }, { "play.page", -1.0 }, { "play.leaving", true } }, error,
								 .4 ) &&
				   runtime.Frame( view, .4 ) && at( "play-stay", 59, 444 ) &&
				   !runtime.CanActivateControl( "play-join", .4 ),
			   "Exit isolates the confirmation from multiplayer commands" );
	}
	if ( std::string( path ).ends_with( "createserver.rui" ) ) {
		Viewport view;
		view.width	= 1280;
		view.height = 720;
		std::string error;
		Check( runtime.SetState( { { "create.draft", true }, { "create.movie", std::string( "video/preview.roq" ) } },
								 error, .1 ) &&
				   runtime.Frame( view, .1 ) && host.movies.size( ) == 1,
			   "Only the arena preview runs its movie" );
		Check( runtime.SetState( { { "create.draft.academy", true } }, error, .2 ) && runtime.Frame( view, .2 ) &&
				   host.movies.size( ) == 2 && host.movies.front( ) == host.movies.back( ),
			   "Changing the preview size retains playback" );
		Check( runtime.SetState( { { "create.movie", std::string( ) } }, error, .3 ) && runtime.Frame( view, .3 ) &&
				   host.stopped.size( ) == 1,
			   "Selecting a still releases the arena movie" );
		// The 640x480 host page is centered in the 1280x720 viewport.
		const auto at = [ & ]( const char *id, float x, float y ) {
			Bounds box;
			return runtime.GetBounds( id, box ) && box.width > 0 && box.height > 0 &&
				   std::abs( box.x - ( 160.0f + 1.5f * x ) ) <= 0.5f && std::abs( box.y - 1.5f * y ) <= 0.5f;
		};
		Check( runtime.SetState( { { "create.draft.numeric", true },
								   { "create.host.label0", std::string( "Host" ) },
								   { "create.draft.academy", false },
								   { "create.extended", false } },
								 error, .4 ) &&
				   runtime.Frame( view, .4 ) && at( "host-slot1", 435, 55 ) && at( "host-begin", 430, 430 ),
			   "Outcast host roster and Begin use the original layout" );
		Check( runtime.SetState( { { "create.draft.academy", true } }, error, .5 ) && runtime.Frame( view, .5 ) &&
				   at( "host-slot1", 207, 55 ) && at( "host-begin", 430, 444 ),
			   "Academy host roster and Begin use the original layout" );
		Check( runtime.SetState( { { "create.extended", true } }, error, .6 ) && runtime.Frame( view, .6 ) &&
				   !runtime.CanActivateControl( "host-slot1", .6 ) && !runtime.CanActivateControl( "host-begin", .6 ),
			   "Extended setup hides the Classic roster and Begin controls" );
		Runtime::EventEffects effects;
		Check( runtime.SetState( { { "create.solo", true },
								   { "create.draft.numeric", false },
								   { "create.host.label0", std::string( ) } },
								 error, .7 ) &&
				   runtime.Frame( view, .7 ) && at( "solo-mode", 170, 60 ),
			   "Solo bypasses Extended without host labels" );
		Check( at( "host-maps", 35, 125 ), "Solo map listing" );
		Check( at( "host-preview", 290, 124 ), "Solo map preview" );
		Check( !runtime.CanActivateControl( "host-begin", .7 ) && !runtime.CanActivateControl( "create_start", .7 ),
			   "Solo hides both public host controls" );
		Check( !runtime.CanActivateControl( "solo-next", .7 ), "Solo Next disabled with no map" );
		const bool emptyNext = runtime.RunEvent( "soloNext", .71, effects, error );
		Check( emptyNext, emptyNext ? "Solo Next guard evaluated" : error.c_str( ) );
		Check( effects.actions.empty( ) && !std::get<bool>( runtime.GetState( ).at( "create.soloRules" ) ),
			   "Solo without maps cannot fall back to hosting or advance" );
		Check( runtime.SetState( { { "create.map_count", 2.0 }, { "create.map_selected", 1.0 } }, error, .8 ) &&
				   runtime.Frame( view, .8 ) && runtime.CanActivateControl( "solo-next", .8 ) &&
				   runtime.RunEvent( "soloNext", .81, effects, error ) && effects.actions.empty( ) &&
				   runtime.Frame( view, .82 ) && at( "solo-timelimit", 5, 220 ) && at( "solo-fraglimit", 5, 240 ) &&
				   at( "host-preview", 290, 124 ) && !runtime.CanActivateControl( "host-map1", .82 ) &&
				   !runtime.CanActivateControl( "solo-mode", .82 ),
			   "First Solo Next presents rules and retains the map preview without starting a game" );
		Check( runtime.RunEvent( "onRightClick::solo-mastery", .825, effects, error ) && effects.actions.size( ) == 1 &&
				   effects.actions.front( ).action == "createDraft" &&
				   std::get<double>( runtime.GetState( ).at( "create.slot" ) ) == -26.0,
			   "Solo Force mastery shares reverse cycling with the Academy host" );
		Check( runtime.SetState( { { "create.draft.duel", true } }, error, .83 ) && runtime.Frame( view, .83 ) &&
				   at( "solo-wins", 5, 240 ) && at( "solo-timelimit", 5, 220 ) &&
				   !runtime.CanActivateControl( "solo-fraglimit", .83 ) &&
				   runtime.RunEvent( "onBack", .84, effects, error ) && effects.actions.empty( ) &&
				   runtime.Frame( view, .85 ) && runtime.CanActivateControl( "solo-mode", .85 ) &&
				   std::get<double>( runtime.GetState( ).at( "create.map_selected" ) ) == 1.0,
			   "Solo Duel uses wins and Back restores the selected map" );
		Check( runtime.RunEvent( "soloNext", .86, effects, error ) && runtime.Frame( view, .87 ) &&
				   runtime.RunEvent( "soloNext", .88, effects, error ) && effects.actions.size( ) == 1 &&
				   effects.actions.front( ).action == "createStart" &&
				   std::get<bool>( runtime.GetState( ).at( "create.solo" ) ) &&
				   runtime.RunEvent( "soloExit", .89, effects, error ) && effects.actions.size( ) == 1 &&
				   effects.actions.front( ).action == "createSoloExit",
			   "Only second Solo Next requests a local start and Exit routes to confirmation" );
	}
	if ( std::string( path ).ends_with( "connect.rui" ) ) {
		Viewport view;
		view.width	= 1280;
		view.height = 720;
		Runtime::EventEffects effects;
		std::string			  error;
		for ( int title = 2; title <= 3; ++title ) {
			const double now = title;
			Check( runtime.SetState( { { "jk.bindTitle", double( title ) },
									   { "connect.map", std::string( "MP" ) },
									   { "connect.endpoint", std::string( "localhost" ) },
									   { "connect.phase", std::string( "Challenge" ) },
									   { "status", std::string( "Retry" ) } },
									 error, now ) &&
					   runtime.Frame( view, now ) && runtime.RunEvent( "onBack", now + .1, effects, error ) &&
					   effects.actions.size( ) == 1 && effects.actions.front( ).action == "connectAbort",
				   "Classic connection uses the session abort callback" );
			effects.actions.clear( );
			Check( runtime.SetState( { { "connect.transfer", true },
									   { "transfer.file", std::string( "pak.pk4 (50%)" ) },
									   { "transfer.bytes", std::string( "4 KB" ) },
									   { "transfer.eta", std::string( "1 s" ) },
									   { "transfer.rate", std::string( "4 KB/s" ) } },
									 error, now + .2 ) &&
					   runtime.Frame( view, now + .2 ) && runtime.RunEvent( "onBack", now + .3, effects, error ) &&
					   effects.actions.size( ) == 1 && effects.actions.front( ).action == "connectAbort",
				   "Classic download accepts transfer rows and cancellation" );
			Check( runtime.SetState( { { "connect.transfer", false } }, error, now + .4 ) &&
					   runtime.Frame( view, now + .4 ),
				   "reconnecting clears the download overlay" );
		}
	}
	if ( std::string( path ).ends_with( "msgbox.rui" ) && std::string( path ).find( "touch" ) == std::string::npos ) {
		Viewport view;
		view.width	= 1280;
		view.height = 720;
		std::string			  error;
		Runtime::EventEffects effects;
		for ( int title = 2; title <= 3; ++title ) {
			const double now = title;
			Check( runtime.SetState( { { "jk.notice", double( title ) },
									   { "visible_mid", true },
									   { "title", std::string( "Test" ) },
									   { "message", std::string( "Connection failed" ) } },
									 error, now ) &&
					   runtime.Frame( view, now ) && runtime.RunEvent( "onActivate", now, effects, error ) &&
					   runtime.Frame( view, now + .05 ) &&
					   runtime.CanActivateControl( title == 2 ? "jk2-notice-ok" : "jk3-notice-ok", now + .05 ) &&
					   !runtime.CanActivateControl( title == 2 ? "jk3-notice-ok" : "jk2-notice-ok", now + .05 ) &&
					   !runtime.CanActivateControl( "msg_mid", now + .05 ) &&
					   runtime.RunEvent( "onBack", now + .1, effects, error ) && effects.actions.size( ) == 1 &&
					   effects.actions.front( ).action == "msgMid",
				   "Classic notice owns one title and Escape acknowledges it" );
		}
		for ( int title = 2; title <= 3; ++title ) {
			const double now = 4 + title;
			Check( runtime.SetState( { { "jk.notice", 0.0 },
									   { "jk.retry", double( title ) },
									   { "visible_mid", false },
									   { "visible_entry", true },
									   { "visible_right", true },
									   { "jk.secret", std::string( "old" ) } },
									 error, now ) &&
					   runtime.RunEvent( "Prompt", now, effects, error ) && runtime.Frame( view, now ) &&
					   std::get<std::string>( runtime.GetState( ).at( "jk.secret" ) ).empty( ) &&
					   runtime.RunEvent( "onActivate", now, effects, error ) && runtime.Frame( view, now + .05 ) &&
					   runtime.CanActivateControl( title == 2 ? "jk2-retry-done" : "jk3-retry-done", now + .05 ) &&
					   runtime.CanActivateControl( "jk3-retry-cancel", now + .05 ) == ( title == 3 ) &&
					   !runtime.CanActivateControl( "msg-entry", now + .05 ) &&
					   runtime.RunEvent( "msgEntered", now + .1, effects, error ) && effects.actions.size( ) == 1 &&
					   effects.actions.front( ).action == "msgLeft" &&
					   runtime.RunEvent( "onBack", now + .2, effects, error ) && effects.actions.size( ) == 1 &&
					   effects.actions.front( ).action == "msgRight" &&
					   std::get<bool>( runtime.GetState( ).at( "jk.escaped" ) ),
				   "Classic server retry clears stale input and routes acceptance and cancellation" );
		}
		Check( runtime.SetState( { { "jk.notice", 0.0 },
								   { "jk.retry", 0.0 },
								   { "visible_entry", false },
								   { "visible_right", false },
								   { "visible_mid", true } },
								 error, 8 ) &&
				   runtime.RunEvent( "onActivate", 8, effects, error ) && runtime.Frame( view, 8.4 ) &&
				   !runtime.CanActivateControl( "jk3-notice-ok", 8.4 ) && runtime.CanActivateControl( "msg_mid", 8.4 ),
			   "Returning to the engine dialog clears the Classic page" );
	}
	if ( !std::string( path ).ends_with( "classic_controls.rui" ) ) {
		runtime.CloseDocument( );
		return;
	}
	Viewport view;
	view.width	= 1280;
	view.height = 720;
	std::string error;
	Check( runtime.SetState( { { "hasLogo", true },
							   { "logoModel", std::string( "models/jk2/map_objects/bespin/jk2logo.lwo" ) },
							   { "logoYaw", 90.0 },
							   { "logoX", 28.5 },
							   { "pause", true } },
							 error, .1 ) &&
			   runtime.Frame( view, .1 ) && host.calls.size( ) == 1 && host.calls[ 0 ].scene.rotation[ 1 ] == 90 &&
			   host.calls[ 0 ].scene.origin[ 0 ] == 28.5 && host.calls[ 0 ].scene.fov == 45,
		   "Outcast campaign model" );
	Check( runtime.SetState( { { "multiplayer", true }, { "rulesPage", 0.0 } }, error, .2 ) &&
			   runtime.Frame( view, .2 ) && host.calls.size( ) == 3 && host.calls[ 1 ].lease != host.calls[ 2 ].lease,
		   "Outcast Rules has independent views of the paired models" );
	Check( runtime.SetState( { { "academy", true } }, error, .3 ) && runtime.Frame( view, .3 ) &&
			   host.calls.size( ) == 3,
		   "Academy uses its own artwork" );
	runtime.CloseDocument( );
	Check( host.released.size( ) == 3, "Classic closes its three model leases" );
}

int main( int argc, char **argv ) {
	for ( int i = 1; i < argc; ++i ) {
		ClassicRuntime( argv[ i ] );
	}
	MovieRuntime( );
	SchemaAndTransactions( );
	ActualRuntime( );
	ZoomedPreview( );
	std::printf( "retained model scene: %u checks passed\n", checks );
}
