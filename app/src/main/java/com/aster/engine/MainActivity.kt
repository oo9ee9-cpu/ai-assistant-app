package com.aster.engine
import android.app.Activity
import android.app.AlertDialog
import android.content.Intent
import android.net.Uri
import java.io.File
import android.os.Bundle
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.drawable.GradientDrawable
import android.widget.FrameLayout
import android.opengl.GLSurfaceView
import android.view.Gravity
import android.view.MotionEvent
import android.view.View
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.PopupMenu
import android.widget.TextView
import android.widget.Toast
import org.json.JSONArray
import org.json.JSONObject
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

class MainActivity:Activity(){
 companion object{init{System.loadLibrary("aster_engine")}}
 private external fun nativeImportModel(path:String,entityId:Int,autoScale:Boolean):String
 private external fun nativeSetPbrTextures(id:Int,albedo:String,normal:String,roughness:String,ao:String,height:String):String
 private external fun nativeSetPbrTiling(id:Int,value:Float)
 private external fun nativeSetAtmosphere(r:Float,g:Float,b:Float,fog:Float,intensity:Float)
 private external fun nativeSetParticleEffect(effect:Int)
 private external fun nativeSetTerrainBrush(x:Float,y:Float,radius:Float,raise:Boolean)
 private external fun nativeSculptTerrain(x:Float,y:Float,strength:Float):Boolean
 private external fun nativeSmoothTerrain(x:Float,y:Float,strength:Float):Boolean
 private external fun nativeFlattenTerrain(x:Float,y:Float,strength:Float):Boolean
 private external fun nativeResetScene()
 private external fun nativeStartEngine()
 private external fun nativeStopEngine()
 private external fun nativePlayMove(forward:Float,strafe:Float,deltaSeconds:Float)
 private external fun nativePlayLook(dx:Float,dy:Float)
 private external fun nativeSetThirdPerson(entityId:Int,enabled:Boolean)
 private external fun nativeAddEntity(kind:Int)
 private external fun nativeSelectEntity(id:Int)
 private external fun nativeDeleteEntity(id:Int)
 private external fun nativeOrbit(dx:Float,dy:Float)
 private external fun nativePan(dx:Float,dy:Float)
 private external fun nativeZoom(factor:Float)
 private external fun nativePickGizmoAxis(x:Float,y:Float):Int
 private external fun nativePickEntity(x:Float,y:Float):Int
 private external fun nativeDragGizmoAxis(axis:Int,dx:Float,dy:Float)
 private external fun nativeSetPosition(id:Int,x:Float,y:Float,z:Float)
 private external fun nativeSnapSelectedToTerrain(gridSize:Float):Boolean
 private external fun nativeGetTerrainHeights():FloatArray
 private external fun nativeSetTerrainHeights(values:FloatArray):Boolean
 private external fun nativeSetEntityScript(id:Int,script:String)
 private external fun nativeSetScale(id:Int,x:Float,y:Float,z:Float)
 private external fun nativeSetRotation(id:Int,x:Float,y:Float,z:Float)
 private external fun nativeSetStatic(id:Int,value:Boolean)
 private external fun nativeSetBodyProperties(id:Int,mass:Float,friction:Float,restitution:Float,gravity:Boolean)
 private external fun nativeSetVelocity(id:Int,x:Float,y:Float,z:Float)
 private external fun nativeGetTransform(id:Int):FloatArray
 private external fun nativeSurfaceCreated()
 private external fun nativeSurfaceChanged(width:Int,height:Int)
 private external fun nativeRender(deltaSeconds:Float)
 private val modelPicker=7201
 private val pbrPicker=7202
 private var pendingPbrEntity=0
 private var pendingModelEntity=0
 private val modelPaths=mutableListOf<String>()
 private val modelByEntity=linkedMapOf<String,String>()
 private val scriptsByEntity=linkedMapOf<String,String>()
 private val componentsByEntity=linkedMapOf<String,JSONObject>()
 private val materialsByEntity=linkedMapOf<String,JSONObject>()
 private val undoStack=java.util.ArrayDeque<String>()
 private lateinit var leftPanel:LinearLayout
 private lateinit var rightPanel:LinearLayout
 private lateinit var leftPanelToggle:TextView
 private lateinit var rightPanelToggle:TextView
 private var leftPanelVisible=true
 private var rightPanelVisible=true
 private var panelsVisible=true
 private var undoing=false
 private var projectId=""
 private var projectName="Untitled Project"
 private var projectTemplate="3D Starter"
 private lateinit var glView:EngineSurfaceView
 private lateinit var editorTop:LinearLayout
 private lateinit var editorWork:LinearLayout
 private lateinit var editorFooter:TextView
 private lateinit var viewportHeader:View
 private lateinit var playJoystick:View
 private val topEditorControls=mutableListOf<View>()
 private lateinit var hierarchy:LinearLayout
 private lateinit var inspectorName:TextView
 private lateinit var pos:TextView
 private lateinit var scale:TextView
 private lateinit var status:TextView
 private val names=mutableListOf<String>()
 private val ids=linkedMapOf<String,Int>()
 private var nextId=1
 private var selected=""
 private var playing=false
 private lateinit var playButton:TextView
 private var gizmo=true
 private var terrainEdit=false
 private var brushRadius=2f
 private var brushStrength=.45f
 private var brushRaise=true
 private var skyR=.34f;private var skyG=.52f;private var skyB=.68f;private var fogDensity=.012f;private var lightIntensity=1.15f
 private var lastBrushX=0f
 private var lastBrushY=0f
 private val bg=Color.rgb(12,17,25);private val panel=Color.rgb(21,29,40);private val head=Color.rgb(16,23,33)
 private val muted=Color.rgb(145,160,180);private val white=Color.rgb(231,238,247);private val cyan=Color.rgb(94,190,220)

 override fun onCreate(savedInstanceState:Bundle?){super.onCreate(savedInstanceState);window.statusBarColor=bg;window.navigationBarColor=bg
  @Suppress("DEPRECATION") window.decorView.systemUiVisibility=View.SYSTEM_UI_FLAG_FULLSCREEN or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
  projectId=intent.getStringExtra("project_id")?:run{val id=ProjectStore.create(this,"My First Project","3D Starter");id}
  loadProject();buildEditor()
 }
 private fun loadProject(){
  val data=ProjectStore.read(this,projectId);projectName=data.optString("name","Untitled Project");projectTemplate=data.optString("template","3D Starter")
  val environment=data.optJSONObject("environment")?:JSONObject();skyR=environment.optDouble("skyR",.34).toFloat();skyG=environment.optDouble("skyG",.52).toFloat();skyB=environment.optDouble("skyB",.68).toFloat();fogDensity=environment.optDouble("fogDensity",.012).toFloat();lightIntensity=environment.optDouble("lightIntensity",1.15).toFloat()
  modelPaths.clear();val saved=data.optJSONArray("assets")?:JSONArray();for(i in 0 until saved.length())modelPaths.add(saved.optString(i));modelByEntity.clear();scriptsByEntity.clear();componentsByEntity.clear();materialsByEntity.clear()
  nativeResetScene();data.optJSONArray("terrainHeights")?.let{savedHeights->if(savedHeights.length()==65*65){val values=FloatArray(savedHeights.length()){i->savedHeights.optDouble(i,0.0).toFloat()};nativeSetTerrainHeights(values)}};names.clear();ids.clear();names.add("Camera");names.add("Directional Light");nextId=1
  val entities=data.optJSONArray("entities")?:JSONArray()
  for(i in 0 until entities.length()){
   val e=entities.getJSONObject(i);val n=e.optString("name","Object_${nextId}")
   // Migrate legacy Directional Light records that were serialized as Cube (kind 0).
   val storedKind=e.optInt("kind",0).coerceIn(0,3);val kind=if(n.equals("Directional Light",true)||n.startsWith("Directional Light_",true))2 else storedKind
   nativeAddEntity(kind);val id=nextId++
   names.add(n);ids[n]=id
   e.optString("assetPath").takeIf{it.isNotBlank()}?.let{modelByEntity[n]=it};e.optString("script").takeIf{it.isNotBlank()}?.let{scriptsByEntity[n]=it};e.optJSONObject("components")?.let{componentsByEntity[n]=it};e.optJSONObject("material")?.let{materialsByEntity[n]=it}
   nativeSetPosition(id,e.optDouble("x",0.0).toFloat(),e.optDouble("y",0.0).toFloat(),e.optDouble("z",0.0).toFloat())
   nativeSetScale(id,e.optDouble("sx",1.0).toFloat(),e.optDouble("sy",1.0).toFloat(),e.optDouble("sz",1.0).toFloat())
   nativeSetRotation(id,e.optDouble("rx",0.0).toFloat(),e.optDouble("ry",0.0).toFloat(),e.optDouble("rz",0.0).toFloat())
   nativeSetStatic(id,e.optBoolean("isStatic",false))
   nativeSetBodyProperties(id,e.optDouble("mass",1.0).toFloat(),e.optDouble("friction",.65).toFloat(),e.optDouble("restitution",.05).toFloat(),e.optBoolean("useGravity",true))
   nativeSetVelocity(id,e.optDouble("vx",0.0).toFloat(),e.optDouble("vy",0.0).toFloat(),e.optDouble("vz",0.0).toFloat())
  }
  selected=ids.keys.lastOrNull()?: "";if(selected.isNotEmpty())nativeSelectEntity(ids[selected]!!)
 }
 private fun saveProject(){
  if(projectId.isEmpty())return
  val array=JSONArray()
  for((name,id) in ids){val v=nativeGetTransform(id);val kind=when{ name.startsWith("Sphere")->1;name.startsWith("Point Light")||name.equals("Directional Light",true)||name.startsWith("Directional Light_")->2;name.startsWith("Camera_")->3;else->0}
   val se=ProjectStore.entity(name,kind,v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9]>.5f,v[10],v[11],v[12],v[13]>.5f,v[14],v[15],v[16]);se.put("assetPath",modelByEntity[name]?:"").put("script",scriptsByEntity[name]?:"").put("components",componentsByEntity[name]?:JSONObject().put("Transform",true).put("Physics",true)).put("material",materialsByEntity[name]?:JSONObject().put("baseColor","#50BFD8").put("metallic",0.0).put("roughness",.72));array.put(se)
  }
  ProjectStore.save(this,projectId,projectName,projectTemplate,array)
  val data=ProjectStore.read(this,projectId);val assets=JSONArray();modelPaths.forEach{assets.put(it)};val terrain=nativeGetTerrainHeights();val terrainJson=JSONArray();terrain.forEach{terrainJson.put(it.toDouble())};data.put("terrainHeights",terrainJson).put("assets",assets).put("playSettings",JSONObject().put("cameraMode","thirdPerson").put("followPlayer",true).put("touchOrbit",true).put("fogEnabled",true)).put("environment",JSONObject().put("skyR",skyR).put("skyG",skyG).put("skyB",skyB).put("fogDensity",fogDensity).put("lightIntensity",lightIntensity));ProjectStore.writeRaw(this,projectId,data)
 }
 private fun buildEditor(){
  val root=LinearLayout(this).apply{orientation=1;setBackgroundColor(bg);setPadding(dp(5),dp(3),dp(5),dp(3))}
  val top=LinearLayout(this).apply{orientation=0;gravity=Gravity.CENTER_VERTICAL;layoutDirection=View.LAYOUT_DIRECTION_RTL};editorTop=top
  top.addView(label("✺ أستر — "+projectName,13,true),LinearLayout.LayoutParams(0,dp(42),1f))
  status=label("● المحرّك يعمل",9);top.addView(status)
  top.addView(action("المشاريع"){saveProject();startActivity(Intent(this@MainActivity,ProjectHubActivity::class.java));finish()})
  top.addView(action("تراجع"){undoLast()})
  top.addView(action("القوائم"){panelsVisible=!panelsVisible;leftPanelVisible=panelsVisible;rightPanelVisible=panelsVisible;leftPanel.visibility=if(leftPanelVisible)View.VISIBLE else View.GONE;rightPanel.visibility=if(rightPanelVisible)View.VISIBLE else View.GONE;updatePanelArrows();glView.requestLayout()})
  top.addView(action("النماذج"){showModelLibrary()})
  top.addView(action("الجو والسماء"){showAtmosphereSettings()})
  top.addView(action("الأدوات"){showToolsPanel()})
  top.addView(action("حفر"){nudgeSelectedHeight("الحفر", -1f)})
  top.addView(action("رفع"){nudgeSelectedHeight("الرفع", 1f)})
  top.addView(action("✓ تثبيت"){confirmPlacement()})
  top.addView(action("إلصاق بالأرضية"){recordUndo();if(nativeSnapSelectedToTerrain(0.5f)){saveProject();glView.requestRender();toast("تم إلصاق العنصر بالشبكة وسطح التضاريس")}else toast("حدد عنصراً صالحاً أولاً")})
  top.addView(action("⛰ تضاريس"){terrainEdit=!terrainEdit;toast(if(terrainEdit)"اسحب على الأرض لتشكيل التضاريس" else "تم إيقاف تعديل التضاريس");glView.requestRender()})
  top.addView(action("الفرشاة"){editTerrainBrush()})
  top.addView(action("تحريك"){gizmo=!gizmo;toast(if(gizmo)"تم تفعيل تحريك المحاور" else "تم تفعيل تدوير الكاميرا")})
  playButton=action("▶ تجربة اللعب"){togglePlay()};top.addView(playButton)
  top.addView(action("الأصول"){showAssetBrowser()})
  top.addView(action("استيراد نموذج"){pickModel()})
  top.addView(action("مواقع النماذج"){showModelSources()})
  root.addView(top)
  val work=LinearLayout(this).apply{orientation=0};editorWork=work
  leftPanel=LinearLayout(this).apply{orientation=1;setBackgroundColor(panel);addView(section("التسلسل الهرمي"))}
  val left=leftPanel
  hierarchy=LinearLayout(this).apply{orientation=1}
  left.addView(hierarchy,LinearLayout.LayoutParams(-1,0,1f));work.addView(left,LinearLayout.LayoutParams(0,-1,.22f))
  leftPanelToggle=action("‹"){leftPanelVisible=!leftPanelVisible;leftPanel.visibility=if(leftPanelVisible)View.VISIBLE else View.GONE;updatePanelArrows();glView.requestLayout()}
  leftPanelToggle.layoutParams=LinearLayout.LayoutParams(dp(22),-1);work.addView(leftPanelToggle)
  val center=LinearLayout(this).apply{orientation=1;viewportHeader=section("منظور المشهد • OpenGL ES 3.0");addView(viewportHeader)}
  val viewport=FrameLayout(this);glView=EngineSurfaceView();viewport.addView(glView,FrameLayout.LayoutParams(-1,-1))
  val joystick=JoystickView(this){forward,strafe->if(playing)glView.queueEvent{nativePlayMove(forward,strafe,1f/60f)}};playJoystick=joystick
  viewport.addView(joystick,FrameLayout.LayoutParams(dp(148),dp(148),Gravity.BOTTOM or Gravity.LEFT).apply{leftMargin=dp(14);bottomMargin=dp(14)})
  joystick.visibility=View.GONE;center.addView(viewport,LinearLayout.LayoutParams(-1,0,1f));work.addView(center,LinearLayout.LayoutParams(0,-1,.56f))
  rightPanel=LinearLayout(this).apply{orientation=1;setBackgroundColor(panel);addView(section("الخصائص"))}
  val right=rightPanel
  inspectorName=label(selected.ifEmpty{"لا يوجد تحديد"},14,true);right.addView(inspectorName)
  val selectedActions=LinearLayout(this).apply{orientation=0;gravity=Gravity.CENTER}
  selectedActions.addView(action("حذف العنصر"){deleteSelected()});selectedActions.addView(action("تكرار"){duplicateSelected()});selectedActions.addView(action("إعادة ضبط"){resetSelected()});selectedActions.addView(action("</> برمجة"){editScript()});selectedActions.addView(action("المكونات والخامة"){editComponentsMaterial()})
  right.addView(selectedActions);right.addView(action("استبدال العنصر بنموذج / رفع GLB"){pickModel()});right.addView(action("تغيير خامة العنصر / رفع خامة"){pickPbrTexture()});right.addView(action("تكرار الخامة UV / Scale"){editPbrTiling()});right.addView(section("التحويل"))
  pos=property("الموقع","اضغط للتعديل");pos.setOnClickListener{editVector(false)};right.addView(pos)
  right.addView(property("الدوران","اضغط للتعديل").apply{setOnClickListener{editTripleDialog("الدوران (راديان)",6){a->val id=ids[selected]?:return@editTripleDialog;nativeSetRotation(id,a[0],a[1],a[2]);saveProject();glView.requestRender()}}})
  scale=property("الحجم","اضغط للتعديل");scale.setOnClickListener{editVector(true)};right.addView(scale)
  right.addView(section("عارض المجسم"));right.addView(property("نوع المجسم","حسب نوع الكائن"));right.addView(property("الخامة","حسب النموذج المستورد"))
  right.addView(section("الفيزياء"));right.addView(property("جسم فيزيائي","اضغط للضبط").apply{setOnClickListener{editPhysics()}});right.addView(property("السرعة","اضغط للتعديل").apply{setOnClickListener{editTripleDialog("السرعة",14){a->ids[selected]?.let{id->nativeSetVelocity(id,a[0],a[1],a[2]);saveProject()}}}})
  rightPanelToggle=action("›"){rightPanelVisible=!rightPanelVisible;rightPanel.visibility=if(rightPanelVisible)View.VISIBLE else View.GONE;updatePanelArrows()}
  rightPanelToggle.layoutParams=LinearLayout.LayoutParams(dp(22),-1);work.addView(rightPanelToggle)
  work.addView(right,LinearLayout.LayoutParams(0,-1,.22f))
  updatePanelArrows()
  root.addView(work,LinearLayout.LayoutParams(-1,0,1f));editorFooter=label("نواة C++20 • حفظ محلي للمشروع • أندرويد",9);root.addView(editorFooter,LinearLayout.LayoutParams(-1,dp(24)))
  setContentView(root);glView.queueEvent{nativeSetAtmosphere(skyR,skyG,skyB,fogDensity,lightIntensity)};if(selected.isNotEmpty())select(selected)else{rebuildHierarchy();refreshInspector()}
 }
 private fun updatePanelArrows(){
  if(::leftPanelToggle.isInitialized){leftPanelToggle.text=if(leftPanelVisible)"‹" else "›";leftPanelToggle.contentDescription=if(leftPanelVisible)"طي التسلسل الهرمي" else "إظهار التسلسل الهرمي"}
  if(::rightPanelToggle.isInitialized){rightPanelToggle.text=if(rightPanelVisible)"›" else "‹";rightPanelToggle.contentDescription=if(rightPanelVisible)"طي الخصائص" else "إظهار الخصائص"}
 }
 private fun showAddMenu(anchor:View){val m=PopupMenu(this,anchor);listOf("Cube","Sphere","Light","Camera").forEachIndexed{i,n->m.menu.add(n).setOnMenuItemClickListener{
  recordUndo();nativeAddEntity(i);val id=nextId++;val name=when(i){2->"Point Light_"+id;3->"Camera_"+id;else->n+"_"+id};names.add(name);ids[name]=id;select(name);saveProject();true
 }};m.show()}
 private fun nudgeSelectedHeight(operation:String,direction:Float){
  val id=ids[selected]?:run{toast("حدد نموذجاً أولاً");return}
  val current=nativeGetTransform(id)
  val amount=EditText(this).apply{hint="المسافة بالمتر";setText("0.5");inputType=8194}
  AlertDialog.Builder(this).setTitle(operation+" النموذج").setMessage("أدخل مقدار الحركة على محور Y.").setView(amount)
   .setNegativeButton("إلغاء",null).setPositiveButton("تطبيق"){_,_->
    val distance=(amount.text.toString().toFloatOrNull()?:0.5f).coerceIn(0.01f,100f)
    recordUndo();nativeSetPosition(id,current[0],current[1]+direction*distance,current[2])
    refreshInspector();glView.requestRender();saveProject()
    toast(if(direction<0)"تم خفض النموذج" else "تم رفع النموذج")
   }.show()
 }
 private fun editTerrainBrush(){
  val radiusValue=label("حجم الفرشاة: %.2f m".format(brushRadius),12,true)
  val strengthValue=label("قوة الرفع والحفر: %.2f".format(brushStrength),12,true)
  val radius=android.widget.SeekBar(this).apply{max=1175;progress=((brushRadius-.25f)/11.75f*1175f).toInt().coerceIn(0,max)}
  val strength=android.widget.SeekBar(this).apply{max=299;progress=((brushStrength-.01f)/2.99f*299f).toInt().coerceIn(0,max)}
  val mode=android.widget.CheckBox(this).apply{text="رفع الأرض (إلغاء التحديد للحفر)";isChecked=brushRaise}
  fun refreshPreview(){
   if(lastBrushX>0f&&lastBrushY>0f)glView.queueEvent{nativeSetTerrainBrush(lastBrushX,lastBrushY,brushRadius,brushRaise)}
   glView.requestRender()
  }
  radius.setOnSeekBarChangeListener(object:android.widget.SeekBar.OnSeekBarChangeListener{
   override fun onProgressChanged(seek:android.widget.SeekBar?,progress:Int,fromUser:Boolean){
    brushRadius=.25f+progress/1175f*11.75f
    radiusValue.text="حجم الفرشاة: %.2f m".format(brushRadius)
    refreshPreview()
   }
   override fun onStartTrackingTouch(seek:android.widget.SeekBar?){}
   override fun onStopTrackingTouch(seek:android.widget.SeekBar?){}
  })
  strength.setOnSeekBarChangeListener(object:android.widget.SeekBar.OnSeekBarChangeListener{
   override fun onProgressChanged(seek:android.widget.SeekBar?,progress:Int,fromUser:Boolean){
    brushStrength=.01f+progress/299f*2.99f
    strengthValue.text="قوة الرفع والحفر: %.2f".format(brushStrength)
   }
   override fun onStartTrackingTouch(seek:android.widget.SeekBar?){}
   override fun onStopTrackingTouch(seek:android.widget.SeekBar?){}
  })
  val box=LinearLayout(this).apply{
   orientation=1;setPadding(dp(16),dp(8),dp(16),dp(4))
   addView(radiusValue);addView(radius,LinearLayout.LayoutParams(-1,dp(44)))
   addView(strengthValue);addView(strength,LinearLayout.LayoutParams(-1,dp(44)))
   addView(mode)
  }
  AlertDialog.Builder(this).setTitle("فرشاة التضاريس").setView(box)
   .setNegativeButton("إغلاق",null).setPositiveButton("تطبيق"){_,_->brushRaise=mode.isChecked;refreshPreview()}
   .setOnCancelListener{refreshPreview()}.show()
 }
 private fun showAtmosphereSettings(){
  val presets=arrayOf("سماء زرقاء","غروب دافئ","سماء رمادية","ليل")
  val colors=arrayOf(floatArrayOf(.34f,.52f,.68f),floatArrayOf(.72f,.34f,.18f),floatArrayOf(.38f,.42f,.46f),floatArrayOf(.035f,.055f,.10f))
  val selectedPreset=colors.indices.minByOrNull{i->kotlin.math.abs(colors[i][0]-skyR)+kotlin.math.abs(colors[i][1]-skyG)+kotlin.math.abs(colors[i][2]-skyB)}?:0
  var chosen=selectedPreset
  val densityLabel=label("كثافة الضباب: %.3f".format(fogDensity),12,true)
  val lightLabel=label("شدة الإضاءة: %.2f".format(lightIntensity),12,true)
  val density=android.widget.SeekBar(this).apply{max=120;progress=(fogDensity*1000).toInt().coerceIn(0,120)}
  val light=android.widget.SeekBar(this).apply{max=400;progress=(lightIntensity*100).toInt().coerceIn(0,400)}
  val radio=android.widget.RadioGroup(this).apply{orientation=1}
  presets.forEachIndexed{i,name->radio.addView(android.widget.RadioButton(this).apply{text=name;id=100+i;isChecked=i==chosen})}
  radio.setOnCheckedChangeListener{_,id->chosen=(id-100).coerceIn(0,3)}
  density.setOnSeekBarChangeListener(object:android.widget.SeekBar.OnSeekBarChangeListener{
   override fun onProgressChanged(s:android.widget.SeekBar?,v:Int,u:Boolean){fogDensity=v/1000f;densityLabel.text="كثافة الضباب: %.3f".format(fogDensity)}
   override fun onStartTrackingTouch(s:android.widget.SeekBar?){}
   override fun onStopTrackingTouch(s:android.widget.SeekBar?){}
  })
  light.setOnSeekBarChangeListener(object:android.widget.SeekBar.OnSeekBarChangeListener{
   override fun onProgressChanged(s:android.widget.SeekBar?,v:Int,u:Boolean){lightIntensity=v/100f;lightLabel.text="شدة الإضاءة: %.2f".format(lightIntensity)}
   override fun onStartTrackingTouch(s:android.widget.SeekBar?){}
   override fun onStopTrackingTouch(s:android.widget.SeekBar?){}
  })
  val box=LinearLayout(this).apply{orientation=1;setPadding(dp(14),dp(8),dp(14),dp(4));addView(radio);addView(densityLabel);addView(density);addView(lightLabel);addView(light)}
  AlertDialog.Builder(this).setTitle("إعدادات الجو والسماء").setView(box).setNegativeButton("إلغاء",null).setPositiveButton("تطبيق"){_,_->
   skyR=colors[chosen][0];skyG=colors[chosen][1];skyB=colors[chosen][2]
   glView.queueEvent{nativeSetAtmosphere(skyR,skyG,skyB,fogDensity,lightIntensity)}
   saveProject();glView.requestRender();toast("تم حفظ إعدادات السماء والضباب والإضاءة")
  }.show()
 }
 private fun confirmPlacement(){
  val id=ids[selected]?:run{toast("حدد نموذجاً لتثبيته");return}
  recordUndo();nativeSetStatic(id,true);nativeSetVelocity(id,0f,0f,0f)
  saveProject();refreshInspector();glView.requestRender()
  toast("✓ تم تثبيت النموذج وإيقاف حركته الفيزيائية")
 }
 private fun select(n:String){selected=n;ids[n]?.let{nativeSelectEntity(it)};inspectorName.text=n;rebuildHierarchy();refreshInspector()}
 private fun rebuildHierarchy(){hierarchy.removeAllViews();names.forEach{n->val row=label((if(n==selected)"◆ " else "◇ ")+n,11);row.setPadding(dp(7),dp(8),dp(2),dp(8));row.setBackgroundColor(if(n==selected)Color.rgb(35,62,77)else Color.TRANSPARENT);row.setOnClickListener{select(n)};hierarchy.addView(row)}}
 private fun editScript(){
  val entityName=selected
  val entityId=ids[entityName]?:return
  val example="// أوامر تعمل كل إطار أثناء اللعب (القيم بالمتر/الثانية)\\n// move(x,y,z) — حركة مستمرة\\n// rotate(x,y,z) — دوران مستمر\\n// set_position(x,y,z) — تحديد الموقع\\n// set_scale(x,y,z) — تحديد الحجم\\n// set_velocity(x,y,z) — سرعة فيزيائية\\nrotate(0, 1, 0)"
  val editor=EditText(this).apply{
   setText(scriptsByEntity[entityName]?:example)
   minLines=8
   gravity=Gravity.TOP or Gravity.START
   textSize=13f
   setTextColor(white)
   setHintTextColor(muted)
   setPadding(dp(12),dp(10),dp(12),dp(10))
   inputType=android.text.InputType.TYPE_CLASS_TEXT or android.text.InputType.TYPE_TEXT_FLAG_MULTI_LINE or android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
   typeface=Typeface.MONOSPACE
   setHorizontallyScrolling(false)
   isVerticalScrollBarEnabled=true
   background=GradientDrawable().apply{setColor(Color.rgb(10,15,22));cornerRadius=dp(8).toFloat();setStroke(dp(1),Color.rgb(65,91,112))}
  }
  val hint=label("الكيان: $entityName  •  احفظ التغييرات قبل إغلاق النافذة",11,true)
  val save=TextView(this).apply{
   text="💾 حفظ السكربت"
   textSize=13f
   typeface=Typeface.DEFAULT_BOLD
   gravity=Gravity.CENTER
   setTextColor(Color.WHITE)
   setPadding(dp(12),0,dp(12),0)
   background=GradientDrawable().apply{setColor(Color.rgb(20,125,105));cornerRadius=dp(8).toFloat()}
   layoutParams=LinearLayout.LayoutParams(0,dp(46),1f).apply{setMargins(dp(3),dp(4),dp(3),dp(4))}
  }
  val cancel=TextView(this).apply{
   text="إلغاء"
   textSize=13f
   typeface=Typeface.DEFAULT_BOLD
   gravity=Gravity.CENTER
   setTextColor(white)
   setPadding(dp(12),0,dp(12),0)
   background=GradientDrawable().apply{setColor(Color.rgb(48,59,73));cornerRadius=dp(8).toFloat()}
   layoutParams=LinearLayout.LayoutParams(0,dp(46),.65f).apply{setMargins(dp(3),dp(4),dp(3),dp(4))}
  }
  val buttons=LinearLayout(this).apply{orientation=0;gravity=Gravity.CENTER_VERTICAL;addView(save);addView(cancel)}
  val content=LinearLayout(this).apply{
   orientation=1
   setPadding(dp(12),dp(8),dp(12),dp(8))
   addView(hint,LinearLayout.LayoutParams(-1,dp(38)))
   addView(buttons,LinearLayout.LayoutParams(-1,dp(54)))
   addView(editor,LinearLayout.LayoutParams(-1,dp(230)))
  }
  val dialog=AlertDialog.Builder(this).setTitle("برمجة الكيان").setView(content).create()
  save.setOnClickListener{
   val scriptText=editor.text.toString()
   recordUndo()
   scriptsByEntity[entityName]=scriptText
   saveProject()
   glView.queueEvent{nativeSetEntityScript(entityId,scriptText)}
   toast("تم حفظ سكربت $entityName وربطه بالمحرك")
   dialog.dismiss()
  }
  cancel.setOnClickListener{dialog.dismiss()}
  dialog.show()
 }
 private fun editComponentsMaterial(){val n=selected;if(n.isBlank()||ids[n]==null)return;val c=componentsByEntity[n]?:JSONObject();val m=materialsByEntity[n]?:JSONObject();val mesh=android.widget.CheckBox(this).apply{text="عرض المجسم";isChecked=c.optBoolean("MeshRenderer",modelByEntity.containsKey(n))};val phys=android.widget.CheckBox(this).apply{text="الفيزياء";isChecked=c.optBoolean("Physics",true)};val script=android.widget.CheckBox(this).apply{text="البرمجة";isChecked=c.optBoolean("Script",scriptsByEntity.containsKey(n))};val color=EditText(this).apply{hint="لون الخامة #RRGGBB";setText(m.optString("baseColor","#50BFD8"))};val metal=EditText(this).apply{hint="المعدنية 0..1";setText(m.optDouble("metallic",0.0).toString());inputType=8194};val rough=EditText(this).apply{hint="الخشونة 0..1";setText(m.optDouble("roughness",.72).toString());inputType=8194};val box=LinearLayout(this).apply{orientation=1;addView(mesh);addView(phys);addView(script);addView(color);addView(metal);addView(rough)};AlertDialog.Builder(this).setTitle("مكونات وخامة: $n").setView(box).setNegativeButton("إلغاء",null).setPositiveButton("حفظ"){_,_->recordUndo();componentsByEntity[n]=JSONObject().put("Transform",true).put("MeshRenderer",mesh.isChecked).put("Physics",phys.isChecked).put("Script",script.isChecked);materialsByEntity[n]=JSONObject().put("baseColor",color.text.toString()).put("metallic",(metal.text.toString().toDoubleOrNull()?:0.0).coerceIn(0.0,1.0)).put("roughness",(rough.text.toString().toDoubleOrNull()?:.72).coerceIn(0.0,1.0));saveProject()}.show()}
 private fun refreshInspector(){val id=ids[selected];if(id==null){pos.text=if(selected=="Directional Light")"إضاءة المشهد • Directional Light" else "لا يوجد تحويل لهذا العنصر";scale.text="لا يوجد مجسم هندسي للضوء";return};val v=nativeGetTransform(id);pos.text="الموقع X %.2f Y %.2f Z %.2f".format(v[0],v[1],v[2]);scale.text="الحجم X %.2f Y %.2f Z %.2f".format(v[3],v[4],v[5])}
 private fun editVector(isScale:Boolean){val id=ids[selected]?:return;val v=nativeGetTransform(id);val off=if(isScale)3 else 0
  val inputs=Array(3){i->EditText(this).apply{setSingleLine();setText(v[off+i].toString());hint=listOf("X","Y","Z")[i];inputType=8194}}
  val box=LinearLayout(this).apply{orientation=0;setPadding(dp(8),0,dp(8),0);inputs.forEach{addView(it,LinearLayout.LayoutParams(0,dp(52),1f))}}
  AlertDialog.Builder(this).setTitle(if(isScale)"تعديل الحجم" else "تعديل الموقع").setView(box).setNegativeButton("إلغاء",null).setPositiveButton("تطبيق"){_,_->recordUndo();val a=FloatArray(3){i->inputs[i].text.toString().toFloatOrNull()?:v[off+i]};if(isScale)nativeSetScale(id,a[0],a[1],a[2])else nativeSetPosition(id,a[0],a[1],a[2]);refreshInspector();glView.requestRender();saveProject()}.show()
 }
 private fun editTripleDialog(title:String,offset:Int,apply:(FloatArray)->Unit){
  val id=ids[selected]?:return;val v=nativeGetTransform(id)
  val fields=Array(3){i->EditText(this).apply{setSingleLine();setText(v[offset+i].toString());hint=listOf("X","Y","Z")[i];inputType=8194}}
  val box=LinearLayout(this).apply{orientation=0;setPadding(dp(8),0,dp(8),0);fields.forEach{addView(it,LinearLayout.LayoutParams(0,dp(52),1f))}}
  AlertDialog.Builder(this).setTitle(title).setView(box).setNegativeButton("إلغاء",null).setPositiveButton("تطبيق"){_,_->recordUndo();apply(FloatArray(3){i->fields[i].text.toString().toFloatOrNull()?:v[offset+i]})}.show()
 }
 private fun editPhysics(){
  val id=ids[selected]?:return;val v=nativeGetTransform(id)
  val fixed=android.widget.CheckBox(this).apply{text="ثابت (Static) — إيقاف الحركة الفيزيائية";isChecked=v[9]>.5f}
  val gravity=android.widget.CheckBox(this).apply{text="استخدام الجاذبية";isChecked=v[13]>.5f}
  val mass=EditText(this).apply{hint="الكتلة";setText(v[10].toString());inputType=8194}
  val friction=EditText(this).apply{hint="الاحتكاك (0..1)";setText(v[11].toString());inputType=8194}
  val bounce=EditText(this).apply{hint="الارتداد (0..1)";setText(v[12].toString());inputType=8194}
  val box=LinearLayout(this).apply{orientation=1;setPadding(dp(12),0,dp(12),0);addView(fixed);addView(gravity);addView(mass);addView(friction);addView(bounce)}
  AlertDialog.Builder(this).setTitle("إعدادات الفيزياء").setView(box).setNegativeButton("إلغاء",null).setPositiveButton("تطبيق"){_,_->
   recordUndo();nativeSetStatic(id,fixed.isChecked)
   nativeSetBodyProperties(id,mass.text.toString().toFloatOrNull()?:v[10],friction.text.toString().toFloatOrNull()?:v[11],bounce.text.toString().toFloatOrNull()?:v[12],gravity.isChecked)
   saveProject();glView.requestRender()
  }.show()
 }
 private fun recordUndo(){if(undoing||projectId.isEmpty())return;saveProject();undoStack.addLast(ProjectStore.read(this,projectId).toString());while(undoStack.size>30)undoStack.removeFirst()}
 private fun undoLast(){if(undoStack.isEmpty()){toast("لا توجد تعديلات للتراجع عنها");return};val raw=undoStack.removeLast();runCatching{ProjectStore.writeRaw(this,projectId,org.json.JSONObject(raw));undoing=true;loadProject();rebuildHierarchy();refreshInspector();glView.requestRender();undoing=false;toast("تم التراجع عن آخر تعديل")}.onFailure{undoing=false;toast("تعذر التراجع عن التعديل")}}
 private fun showAssetBrowser(){
  val files=ProjectStore.assetFiles(this,projectId)
  if(files.isEmpty()){AlertDialog.Builder(this).setTitle("متصفح الأصول").setMessage("لا توجد نماذج مستوردة. أضف ملف GLB أو glTF أولاً.").setPositiveButton("استيراد نموذج"){_,_->pickModel()}.setNegativeButton("إغلاق",null).show();return}
  val content=LinearLayout(this).apply{orientation=1;setPadding(dp(12),dp(4),dp(12),dp(4))}
  val scroll=android.widget.ScrollView(this).apply{addView(content)}
  fun refresh(){
   content.removeAllViews()
   ProjectStore.assetFiles(this,projectId).forEach{file->
    val row=LinearLayout(this).apply{orientation=0;gravity=Gravity.CENTER_VERTICAL}
    row.addView(label(file.name,11),LinearLayout.LayoutParams(0,dp(48),1f))
    row.addView(action("＋ إضافة للعالم"){addLibraryModel(file)})
    row.addView(action("حذف"){ 
     AlertDialog.Builder(this).setTitle("حذف الأصل").setMessage("سيُحذف الملف من المشروع نهائياً. هل تريد المتابعة؟")
      .setNegativeButton("إلغاء",null).setPositiveButton("حذف"){_,_->
       recordUndo()
       val relative=file.relativeTo(File(ProjectStore.storagePath(this),projectId)).invariantSeparatorsPath
       runCatching{ProjectStore.deleteAsset(this,projectId,relative)}.onSuccess{
        modelPaths.remove(relative);saveProject();refresh();toast("تم حذف الأصل")
       }.onFailure{toast(it.message?:"تعذر حذف الأصل")}
      }.show()
    })
    content.addView(row)
   }
  }
  refresh()
  AlertDialog.Builder(this).setTitle("أصول المشروع").setView(scroll).setPositiveButton("إغلاق",null).setNeutralButton("استيراد"){_,_->pickModel()}.show()
 }
 private fun pickPbrTexture(){val id=ids[selected]?:return;pendingPbrEntity=id;startActivityForResult(Intent(Intent.ACTION_OPEN_DOCUMENT).apply{addCategory(Intent.CATEGORY_OPENABLE);type="*/*";putExtra(Intent.EXTRA_MIME_TYPES,arrayOf("application/zip","image/png","image/jpeg","application/octet-stream"))},pbrPicker)}
 private fun editPbrTiling(){val id=ids[selected]?:return;val name=selected;val mat=materialsByEntity[name]?:JSONObject();val field=EditText(this).apply{hint="UV Tiling (0.1 - 64)";setText(mat.optDouble("uvTiling",4.0).toString());inputType=8194};AlertDialog.Builder(this).setTitle("تكرار الخامة").setMessage("قيمة أكبر تعني تكرار التفاصيل أكثر وتقليل تمددها.").setView(field).setNegativeButton("إلغاء",null).setPositiveButton("تطبيق"){_,_->val v=(field.text.toString().toFloatOrNull()?:4f).coerceIn(.1f,64f);mat.put("uvTiling",v.toDouble());materialsByEntity[name]=mat;glView.queueEvent{nativeSetPbrTiling(id,v)};saveProject();glView.requestRender()}.show()}
 private fun showModelLibrary(){
  val content=LinearLayout(this).apply{orientation=1;setPadding(dp(12),dp(6),dp(12),dp(6))}
  val scroll=android.widget.ScrollView(this).apply{addView(content)}
  val dialog=AlertDialog.Builder(this).setTitle("مكتبة النماذج ثلاثية الأبعاد").setView(scroll)
   .setNegativeButton("إغلاق",null).setNeutralButton("استعراض النماذج وتنزيلها"){_,_->showModelSources()}.setPositiveButton("＋ رفع نموذج",null).create()
  fun refresh(){
   content.removeAllViews()
   content.addView(label("نماذج المشروع • اضغط إضافة لإدراج نسخة جديدة في العالم",10,true))
   val assets=ProjectStore.assetFiles(this,projectId)
   if(assets.isEmpty())content.addView(label("المكتبة فارغة حالياً. ارفع نموذجاً من زر (رفع نموذج).",10))
   assets.forEach{file->
    val row=LinearLayout(this).apply{orientation=0;gravity=Gravity.CENTER_VERTICAL;setPadding(dp(5),dp(3),dp(5),dp(3))}
    val detail=LinearLayout(this).apply{orientation=1}
    detail.addView(label(file.name,11,true))
    detail.addView(label(file.extension.uppercase()+" • "+(file.length()/1024).coerceAtLeast(1)+" KB",8))
    row.addView(detail,LinearLayout.LayoutParams(0,dp(52),1f))
    row.addView(action("＋ إضافة للعالم"){addLibraryModel(file)})
    content.addView(row)
   }
   content.addView(section("مصادر النماذج عبر الإنترنت"))
   content.addView(action("استعراض مواقع النماذج وتنزيلها"){showModelSources()})
  }
  dialog.setOnShowListener{dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener{dialog.dismiss();pendingModelEntity=0;pickModel()}}
  refresh();dialog.show()
 }
 private fun addLibraryModel(file:File){
  val relative=file.relativeTo(File(ProjectStore.storagePath(this),projectId)).invariantSeparatorsPath
  if(!modelPaths.contains(relative))modelPaths.add(relative)
  recordUndo();nativeAddEntity(0);val id=nextId++;val name=file.nameWithoutExtension.take(40)+"_"+id
  names.add(name);ids[name]=id;modelByEntity[name]=relative
  nativeSetPosition(id,0f,1f,0f);nativeSetStatic(id,true);select(name);saveProject()
  glView.queueEvent{val msg=nativeImportModel(file.absolutePath,id,true);runOnUiThread{toast(msg);if(msg=="تم استيراد النموذج وعرضه"){saveProject();refreshInspector()};glView.requestRender()}}
 }
 private fun pickModel(){startActivityForResult(Intent(Intent.ACTION_OPEN_DOCUMENT).apply{addCategory(Intent.CATEGORY_OPENABLE);type="*/*";putExtra(Intent.EXTRA_MIME_TYPES,arrayOf("model/gltf-binary","model/gltf+json","model/obj","model/stl","application/octet-stream"))},modelPicker)}

 @Deprecated("Use Activity Result API")
 override fun onActivityResult(requestCode:Int,resultCode:Int,data:Intent?){
  super.onActivityResult(requestCode,resultCode,data)
  if(resultCode!=RESULT_OK)return
  if(requestCode==pbrPicker){
   val uri=data?.data?:return
   val id=pendingPbrEntity
   val name=ids.entries.firstOrNull{it.value==id}?.key?:return
   toast("جارٍ نسخ وفحص ملفات الخامة…")
   Thread({
    val imported=runCatching{ProjectStore.importPbrTexture(this,projectId,uri)}
    runOnUiThread{
     imported.onSuccess{maps->
      val mat=materialsByEntity[name]?:JSONObject()
      val path={key:String->maps.optString(key,"")}
      glView.queueEvent{
       val msg=nativeSetPbrTextures(id,path("albedo"),path("normal"),path("roughness"),path("ao"),path("height"))
       runOnUiThread{
        if(msg=="تم تطبيق خرائط PBR"){
         recordUndo()
         for(key in listOf("albedo","normal","roughness","ao","height"))if(maps.has(key))mat.put(key+"Path",maps.optString(key))
         materialsByEntity[name]=mat
         saveProject()
         toast("تم تطبيق الخامة وحفظها")
        }else toast(msg.ifBlank{"تعذر تطبيق الخامة"})
        glView.requestRender()
       }
      }
     }.onFailure{error->toast(error.message?.take(120)?: "تعذر استيراد الخامة")}
    }
   },"aster-pbr-import").start()
   return
  }
  if(requestCode==modelPicker&&resultCode==RESULT_OK){val uri=data?.data?:return;runCatching{ProjectStore.importModel(this,projectId,uri)}.onSuccess{relative->if(!modelPaths.contains(relative))modelPaths.add(relative);recordUndo();var id=pendingModelEntity;var n=ids.entries.firstOrNull{it.value==id}?.key?:"";if(id==0||n.isBlank()){nativeAddEntity(0);id=nextId++;n=if(ids.containsKey("شخصية اللاعب"))"شخصية اللاعب_$id" else "شخصية اللاعب";names.add(n);ids[n]=id;nativeSetPosition(id,0f,1.2f,0f);componentsByEntity[n]=JSONObject().put("Transform",true).put("MeshRenderer",true).put("Physics",true);materialsByEntity[n]=JSONObject().put("baseColor","#50BFD8").put("metallic",0.0).put("roughness",.72)};modelByEntity[n]=relative;select(n);saveProject();val path=File(ProjectStore.storagePath(this),"$projectId/$relative").absolutePath;glView.queueEvent{val msg=nativeImportModel(path,id,true);runOnUiThread{if(msg=="تم استيراد النموذج وعرضه"){saveProject();refreshInspector()};toast(msg)}}}.onFailure{toast(it.message?:"تعذر استيراد النموذج")}}
 }
 private fun deleteSelected(){
  val id=ids[selected]?:return
  recordUndo();nativeDeleteEntity(id);ids.remove(selected);names.remove(selected);modelByEntity.remove(selected);scriptsByEntity.remove(selected);componentsByEntity.remove(selected);materialsByEntity.remove(selected)
  selected=ids.keys.lastOrNull()?:"";if(selected.isNotEmpty())nativeSelectEntity(ids[selected]!!)
  rebuildHierarchy();refreshInspector();saveProject();glView.requestRender();toast("تم حذف العنصر")
 }
 private fun duplicateSelected(){
  val v=nativeGetTransform(ids[selected]?:return)
  val kind=when{selected.startsWith("Sphere")->1;selected.startsWith("Point Light")->2;selected.startsWith("Camera_")->3;else->0}
  recordUndo();nativeAddEntity(kind);val id=nextId++;val name=selected+"_نسخة_"+id
  names.add(name);ids[name]=id
  modelByEntity[selected]?.let{modelByEntity[name]=it};scriptsByEntity[selected]?.let{scriptsByEntity[name]=it};componentsByEntity[selected]?.let{componentsByEntity[name]=JSONObject(it.toString())};materialsByEntity[selected]?.let{materialsByEntity[name]=JSONObject(it.toString())}
  nativeSetPosition(id,v[0]+1f,v[1],v[2]);nativeSetScale(id,v[3],v[4],v[5]);nativeSetRotation(id,v[6],v[7],v[8])
  nativeSetStatic(id,v[9]>.5f);nativeSetBodyProperties(id,v[10],v[11],v[12],v[13]>.5f);nativeSetVelocity(id,v[14],v[15],v[16])
  select(name);saveProject();glView.requestRender()
 }
 private fun resetSelected(){
  val id=ids[selected]?:return;recordUndo();nativeSetPosition(id,0f,0f,0f);nativeSetRotation(id,0f,0f,0f);nativeSetScale(id,1f,1f,1f);nativeSetVelocity(id,0f,0f,0f)
  refreshInspector();saveProject();glView.requestRender()
 }
 private fun addPlayableBox(name:String,x:Float,y:Float,z:Float,sx:Float,sy:Float,sz:Float){
  nativeAddEntity(0)
  val id=nextId++
  names.add(name);ids[name]=id
  nativeSetPosition(id,x,y,z);nativeSetScale(id,sx,sy,sz)
  nativeSetStatic(id,true);nativeSetBodyProperties(id,1f,.82f,0f,false)
  componentsByEntity[name]=JSONObject().put("Transform",true).put("MeshRenderer",true).put("Physics",true)
  materialsByEntity[name]=JSONObject().put("baseColor","#8C9AA6").put("metallic",0.0).put("roughness",.9)
 }
 private fun ensurePlayableWorld(){
  if(ids.keys.any{it=="شخصية اللاعب"})return
  // A compact 32 x 32 walkable town is generated once and saved into this project.
  nativeAddEntity(0)
  val playerId=nextId++
  names.add("شخصية اللاعب");ids["شخصية اللاعب"]=playerId
  nativeSetPosition(playerId,0f,1.05f,7f);nativeSetScale(playerId,.38f,.9f,.38f)
  nativeSetStatic(playerId,false);nativeSetBodyProperties(playerId,1f,.72f,0f,true)
  componentsByEntity["شخصية اللاعب"]=JSONObject().put("Transform",true).put("MeshRenderer",true).put("Physics",true)
  materialsByEntity["شخصية اللاعب"]=JSONObject().put("baseColor","#35BDE0").put("metallic",0.0).put("roughness",.65)
  // Ground and two crossing roads.
  addPlayableBox("World_Ground",0f,-.24f,0f,16f,.22f,16f)
  addPlayableBox("Road_Main",0f,-.105f,0f,2.25f,.035f,16f)
  addPlayableBox("Road_Cross",0f,-.10f,-1f,16f,.04f,2.0f)
  // Sidewalk strips.
  for(side in listOf(-1f,1f)){
   addPlayableBox("Sidewalk_${if(side<0)"L" else "R"}",side*2.65f,-.06f,0f,.34f,.12f,15.5f)
  }
  // Nine small houses around the streets, each with a raised roof and doorway.
  val plots=listOf(-1f,1f)
  var house=1
  for(xSide in plots)for(zSide in plots){
   val x=xSide*6.0f;val z=zSide*6.0f
   addPlayableBox("House_${house}_Body",x,1.15f,z,1.65f,1.25f,1.55f)
   addPlayableBox("House_${house}_Roof",x,2.55f,z,1.82f,.22f,1.72f)
   addPlayableBox("House_${house}_Door",x,0.55f,z-1.57f,.38f,.72f,.07f)
   house++
  }
  // Trees and simple street lamps create recognizable landmarks and collision.
  var tree=1
  for(x in listOf(-11f,11f))for(z in listOf(-10f,-5f,1f,6f,11f)){
   addPlayableBox("Tree_${tree}_Trunk",x,.75f,z,.22f,.78f,.22f)
   addPlayableBox("Tree_${tree}_Crown",x,1.85f,z,.82f,.82f,.82f)
   tree++
  }
  var lamp=1
  for(z in listOf(-12f,-4f,4f,12f)){
   addPlayableBox("Lamp_${lamp}_Pole",-3.4f,1.65f,z,.08f,1.65f,.08f)
   addPlayableBox("Lamp_${lamp}_Head",-3.4f,3.35f,z,.28f,.12f,.28f)
   lamp++
  }
  rebuildHierarchy()
  saveProject()
 }
 private fun togglePlay(){
  if(!playing){
   ensurePlayableWorld()
   var playerEntry=ids.entries.firstOrNull{it.key=="شخصية اللاعب"}?.let{it.key to it.value} ?: ids.entries.firstOrNull{it.key.contains("Player",true)}?.let{it.key to it.value} ?: ids.entries.firstOrNull{(it.key.startsWith("Cube")||it.key.startsWith("Sphere")) && nativeGetTransform(it.value)[9]<.5f}?.let{it.key to it.value}
   if(playerEntry==null){
    recordUndo()
    nativeAddEntity(0)
    val id=nextId++
    val name=if(ids.containsKey("شخصية اللاعب"))"شخصية اللاعب_$id" else "شخصية اللاعب"
    names.add(name);ids[name]=id
    nativeSetPosition(id,0f,1.2f,0f)
    componentsByEntity[name]=JSONObject().put("Transform",true).put("MeshRenderer",true).put("Physics",true)
    materialsByEntity[name]=JSONObject().put("baseColor","#50BFD8").put("metallic",0.0).put("roughness",.72)
    playerEntry=name to id
    rebuildHierarchy()
   }
   // Imported GLTF/GLB/OBJ/STL entities receive lightweight transform-sized box bodies in play mode.
   for((entityName,entityId) in ids){
    if(modelByEntity.containsKey(entityName)){
     nativeSetStatic(entityId,false)
     nativeSetBodyProperties(entityId,1f,.68f,.05f,true)
     nativeSetVelocity(entityId,0f,0f,0f)
     componentsByEntity[entityName]?.put("Physics",true)?.put("BoxCollider",true)
    }
   }
   val cameraTarget=playerEntry.second
   selected=playerEntry.first
   nativeSelectEntity(cameraTarget)
   saveProject()
   glView.queueEvent{
    for((entityName,entityId) in ids){nativeSetEntityScript(entityId,if(componentsByEntity[entityName]?.optBoolean("Script",true)==false) "" else scriptsByEntity[entityName]?:"")}
    if(cameraTarget>0)nativeSelectEntity(cameraTarget)
    nativeStartEngine()
    if(cameraTarget>0)nativeSetThirdPerson(cameraTarget,true)
   }
   playing=true;playButton.text="↩ العودة إلى التطوير";status.visibility=View.GONE
   for(i in 0 until editorTop.childCount){val child=editorTop.getChildAt(i);child.visibility=if(child===playButton)View.VISIBLE else View.GONE}
   leftPanel.visibility=View.GONE;rightPanel.visibility=View.GONE;leftPanelToggle.visibility=View.GONE;rightPanelToggle.visibility=View.GONE;viewportHeader.visibility=View.GONE;editorFooter.visibility=View.GONE;playJoystick.visibility=View.VISIBLE;toast("بدأت التجربة — اسحب يمين الشاشة لتدوير الكاميرا")
  }else{
   nativeSetThirdPerson(0,false);nativeStopEngine();playing=false;playButton.text="▶ تجربة اللعب";status.visibility=View.VISIBLE
   for(i in 0 until editorTop.childCount)editorTop.getChildAt(i).visibility=View.VISIBLE
   leftPanel.visibility=if(leftPanelVisible)View.VISIBLE else View.GONE;rightPanel.visibility=if(rightPanelVisible)View.VISIBLE else View.GONE;leftPanelToggle.visibility=View.VISIBLE;rightPanelToggle.visibility=View.VISIBLE;updatePanelArrows();viewportHeader.visibility=View.VISIBLE;editorFooter.visibility=View.VISIBLE;playJoystick.visibility=View.GONE;refreshInspector();saveProject();glView.requestRender();toast("عدت إلى وضع التطوير")
  }
 }
 private fun showToolsPanel(){
  val box=LinearLayout(this).apply{orientation=1;setPadding(dp(14),dp(6),dp(14),dp(6))}
  val scroll=android.widget.ScrollView(this).apply{addView(box)}
  val id=ids[selected]?:0
  val initial=if(id>0)nativeGetTransform(id) else FloatArray(17)
  val sphereTitle=label("حجم الدائرة المحددة",11,true)
  val sphereValue=label("اختر Sphere ثم اسحب لتغيير الحجم",9)
  val sphere=android.widget.SeekBar(this).apply{max=190;progress=100;isEnabled=selected.startsWith("Sphere")}
  sphere.setOnSeekBarChangeListener(object:android.widget.SeekBar.OnSeekBarChangeListener{
   override fun onProgressChanged(seek:android.widget.SeekBar?,progress:Int,fromUser:Boolean){
    if(!fromUser||id<=0)return
    val factor=.1f+progress/100f
    sphereValue.text="الحجم: %.2f×".format(factor)
    glView.queueEvent{nativeSetScale(id,initial[3]*factor,initial[4]*factor,initial[5]*factor)}
    refreshInspector();glView.requestRender()
   }
   override fun onStartTrackingTouch(seek:android.widget.SeekBar?){}
   override fun onStopTrackingTouch(seek:android.widget.SeekBar?){saveProject()}
  })
  box.addView(section("حجم الدائرة"));box.addView(sphereTitle);box.addView(sphereValue);box.addView(sphere)
  val floorValue=label("ارتفاع العنصر المحدد: %.2f m".format(if(id>0)initial[1] else 0f),9)
  val floor=android.widget.SeekBar(this).apply{max=400;progress=200;isEnabled=id>0}
  floor.setOnSeekBarChangeListener(object:android.widget.SeekBar.OnSeekBarChangeListener{
   override fun onProgressChanged(seek:android.widget.SeekBar?,progress:Int,fromUser:Boolean){
    if(!fromUser||id<=0)return
    val y=(progress-200)/20f
    floorValue.text="ارتفاع العنصر: %.2f m".format(y)
    glView.queueEvent{nativeSetPosition(id,initial[0],y,initial[2])}
    refreshInspector();glView.requestRender()
   }
   override fun onStartTrackingTouch(seek:android.widget.SeekBar?){}
   override fun onStopTrackingTouch(seek:android.widget.SeekBar?){saveProject()}
  })
  box.addView(section("ارتفاع الأرض / العنصر"));box.addView(floorValue);box.addView(floor)
  box.addView(section("معاينة الخامات ورفع خامة من الهاتف"))
  val material=materialsByEntity[selected]?:JSONObject()
  val previews=LinearLayout(this).apply{orientation=0;gravity=Gravity.CENTER_VERTICAL}
  val maps=listOf("albedo" to "أساسية","normal" to "طبيعية","roughness" to "خشونة","ao" to "إضاءة","height" to "ارتفاع")
  maps.forEach{(key,title)->
   val card=LinearLayout(this).apply{orientation=1;gravity=Gravity.CENTER;setPadding(dp(5),dp(4),dp(5),dp(4));setBackgroundColor(Color.rgb(34,48,64))}
   val swatch=View(this).apply{setBackgroundColor(when(key){"albedo"->Color.rgb(75,145,180);"normal"->Color.rgb(125,85,170);"roughness"->Color.rgb(125,125,125);else->Color.rgb(90,110,85)})}
   card.addView(swatch,LinearLayout.LayoutParams(dp(44),dp(34)))
   card.addView(label(if(material.optString(key+"Path").isBlank())title else "✓ "+title,8,true))
   previews.addView(card,LinearLayout.LayoutParams(0,dp(64),1f))
  }
  box.addView(previews)
  box.addView(action("＋ رفع / استبدال خرائط الخامة من الهاتف"){pickPbrTexture()})
  box.addView(section("أدوات التضاريس"))
  box.addView(section("مؤثرات الجسيمات • GLES 3.0"))
  box.addView(action("إيقاف المؤثرات"){glView.queueEvent{nativeSetParticleEffect(0)};toast("تم إيقاف الجسيمات")})
  box.addView(action("غبار"){glView.queueEvent{nativeSetParticleEffect(1)};toast("تم تفعيل تأثير الغبار")})
  box.addView(action("شرر"){glView.queueEvent{nativeSetParticleEffect(2)};toast("تم تفعيل تأثير الشرر")})
  box.addView(action("مطر"){glView.queueEvent{nativeSetParticleEffect(3)};toast("تم تفعيل تأثير المطر")})
  box.addView(action("⛰ تشغيل فرشاة التضاريس"){terrainEdit=true;brushRaise=true;toast("اسحب على الأرض لرفعها");glView.requestRender()})
  box.addView(action("رفع الأرض"){terrainEdit=true;brushRaise=true;glView.requestRender();toast("وضع رفع الأرض مفعّل")})
  box.addView(action("عمل حفرة"){terrainEdit=true;brushRaise=false;glView.requestRender();toast("وضع الحفر مفعّل")})
  box.addView(action("إعدادات الفرشاة (الحجم والقوة)"){editTerrainBrush()})
  box.addView(action("تسوية التضاريس حول موضع الفرشاة"){if(lastBrushX>0f&&lastBrushY>0f){glView.queueEvent{if(nativeSmoothTerrain(lastBrushX,lastBrushY,.72f))runOnUiThread{saveProject()}};toast("تم تطبيق تسوية ناعمة") }else toast("حرّك الفرشاة فوق الأرض أولاً")})
  box.addView(action("تسوية إلى ارتفاع نقطة الفرشاة"){if(lastBrushX>0f&&lastBrushY>0f){glView.queueEvent{if(nativeFlattenTerrain(lastBrushX,lastBrushY,1.0f))runOnUiThread{saveProject()}};toast("تم تسوية المنطقة إلى ارتفاع مركز الفرشاة")}else toast("حرّك الفرشاة فوق الأرض أولاً")})
  box.addView(action("إيقاف تعديل التضاريس"){terrainEdit=false;glView.requestRender();toast("تم إيقاف فرشاة التضاريس")})
  AlertDialog.Builder(this).setTitle("لوحة أدوات العالم").setView(scroll).setPositiveButton("حفظ وإغلاق"){_,_->saveProject();refreshInspector();glView.requestRender()}.setNegativeButton("إغلاق",null).show()
 }
 private fun showModelSources(){
  val content=LinearLayout(this).apply{orientation=1;setPadding(dp(12),dp(6),dp(12),dp(6))}
  val scroll=android.widget.ScrollView(this).apply{addView(content)}
  val dialog=AlertDialog.Builder(this).setTitle("استعراض وتنزيل النماذج").setView(scroll).setPositiveButton("إغلاق",null).create()
  fun externalSources(){
   content.addView(section("مصادر خارجية"))
   val entries=arrayOf(
    "Poly Haven — CC0" to "https://polyhaven.com/models",
    "Kenney — أصول مجانية" to "https://kenney.nl/assets",
    "Quaternius — أصول مجانية" to "https://quaternius.com",
    "Sketchfab — اختر Downloadable وGLB" to "https://sketchfab.com/3d-models"
   )
   entries.forEach{(title,url)->content.addView(action(title){startActivity(Intent(Intent.ACTION_VIEW,android.net.Uri.parse(url)))})}
   content.addView(label("تحقق من الترخيص والإسناد. الصيغ التي يستوردها المحرك فعلياً: GLB وGLTF وOBJ وSTL.",10))
  }
  content.addView(label("كتالوج النماذج المتاحة للتنزيل • GLB",11,true))
  content.addView(label("جارٍ تحميل قائمة النماذج…",10))
  dialog.setOnShowListener{
   Thread({
    val result=runCatching{ProjectStore.repositoryModelIndex()}
    runOnUiThread{
     content.removeAllViews()
     content.addView(label("كتالوج النماذج • GLB",11,true))
     result.onSuccess{models->
      if(models.isEmpty())content.addView(label("لا توجد نماذج متاحة حالياً في الكتالوج.",10))
      models.forEach{(name,size)->
       val file=File(ProjectStore.assetFolder(this,projectId),name)
       val row=LinearLayout(this).apply{orientation=0;gravity=Gravity.CENTER_VERTICAL}
       val details=LinearLayout(this).apply{orientation=1}
       details.addView(label(name,10,true))
       details.addView(label((size/1024).coerceAtLeast(1).toString()+" KB",8))
       row.addView(details,LinearLayout.LayoutParams(0,dp(52),1f))
       val button=action(if(file.isFile)"＋ إضافة للعالم" else "تنزيل وإضافة"){}
       button.setOnClickListener{
        button.isEnabled=false
        Thread({
         val downloaded=if(file.isFile)runCatching{name} else runCatching{ProjectStore.downloadRepositoryModel(this,projectId,name)}
         runOnUiThread{
          downloaded.onSuccess{relative->
           val local=File(ProjectStore.storagePath(this),projectId+"/"+relative)
           addLibraryModel(local)
           toast("تمت إضافة النموذج إلى العالم")
          }.onFailure{toast(it.message?.take(120)?:"تعذر تنزيل النموذج")}
          button.isEnabled=true
         }
        },"aster-model-download").start()
       }
       row.addView(button);content.addView(row)
      }
     }.onFailure{content.addView(label("تعذر تحميل الكتالوج: "+(it.message?: "خطأ اتصال"),10))}
     externalSources()
    }
   },"aster-model-catalog").start()
  }
  dialog.show()
 }
 private fun label(s:String,size:Int,bold:Boolean=false)=TextView(this).apply{text=s;textSize=size.toFloat();setTextColor(if(s.contains("CORE ONLINE"))Color.rgb(105,220,170)else white);if(bold)typeface=Typeface.DEFAULT_BOLD;gravity=Gravity.CENTER_VERTICAL;layoutDirection=View.LAYOUT_DIRECTION_RTL;textDirection=View.TEXT_DIRECTION_FIRST_STRONG;setPadding(dp(6),dp(5),dp(5),dp(5))}
 private fun section(s:String)=label(s,9,true).apply{setTextColor(muted);setBackgroundColor(head)}
 private fun property(k:String,v:String)=label("$k   $v",9).apply{setPadding(dp(7),dp(8),dp(3),dp(8))}
 private fun action(s:String,fn:(View)->Unit)=label(s,9,true).apply{gravity=Gravity.CENTER;setBackgroundColor(Color.rgb(29,39,53));layoutParams=LinearLayout.LayoutParams(-2,dp(30)).apply{setMargins(dp(2),0,dp(2),0)};setOnClickListener{fn(it)}}
 private fun toast(s:String)=Toast.makeText(this,s,Toast.LENGTH_SHORT).show()
 private fun dp(n:Int)=(n*resources.displayMetrics.density).toInt()
 override fun onPause(){if(playing){nativeStopEngine();playing=false};if(projectId.isNotEmpty())saveProject();if(::glView.isInitialized)glView.onPause();super.onPause()}
 override fun onResume(){super.onResume();if(::glView.isInitialized)glView.onResume()}
 override fun onBackPressed(){saveProject();startActivity(Intent(this,ProjectHubActivity::class.java));finish()}
 private inner class JoystickView(context:android.content.Context,private val onMove:(Float,Float)->Unit):View(context){
  private val paint=Paint(Paint.ANTI_ALIAS_FLAG);private var cx=0f;private var cy=0f;private var knobX=0f;private var knobY=0f;private var active=false
  override fun onDraw(canvas:Canvas){super.onDraw(canvas);if(cx==0f){cx=width*.5f;cy=height*.5f;knobX=cx;knobY=cy};paint.color=0x553A5268;canvas.drawCircle(cx,cy,width*.43f,paint);paint.color=0xAA9BC9DA.toInt();paint.style=Paint.Style.STROKE;paint.strokeWidth=dp(2).toFloat();canvas.drawCircle(cx,cy,width*.43f,paint);paint.style=Paint.Style.FILL;paint.color=if(active)0xFF54B9D4.toInt() else 0xDDDAEAF0.toInt();canvas.drawCircle(knobX,knobY,width*.19f,paint)}
  override fun onTouchEvent(event:MotionEvent):Boolean{when(event.actionMasked){MotionEvent.ACTION_DOWN,MotionEvent.ACTION_MOVE->{active=true;val dx=event.x-cx;val dy=event.y-cy;val max=width*.28f;val len=kotlin.math.hypot(dx,dy).coerceAtMost(max);val scale=if(kotlin.math.hypot(dx,dy)>max)max/kotlin.math.hypot(dx,dy) else 1f;knobX=cx+dx*scale;knobY=cy+dy*scale;onMove((-dy/max).coerceIn(-1f,1f),(dx/max).coerceIn(-1f,1f));invalidate();return true};MotionEvent.ACTION_UP,MotionEvent.ACTION_CANCEL->{active=false;knobX=cx;knobY=cy;onMove(0f,0f);invalidate();return true}};return true}
 }
 private inner class EngineSurfaceView:GLSurfaceView(this@MainActivity){
  private var x0=0f;private var y0=0f;private var downX=0f;private var downY=0f;private var touchMoved=false;private var oldDist=0f;private var activeAxis=0
  init{setEGLContextClientVersion(3);preserveEGLContextOnPause=true
   setRenderer(object:Renderer{var last=0L;override fun onSurfaceCreated(gl:GL10?,c:EGLConfig?){nativeSurfaceCreated();nativeSetAtmosphere(skyR,skyG,skyB,fogDensity,lightIntensity);last=System.nanoTime();for((n,relative) in modelByEntity.toMap()){val path=File(ProjectStore.storagePath(this@MainActivity),"$projectId/$relative").absolutePath;nativeImportModel(path,ids[n]?:continue,false)};for((n,m) in materialsByEntity){val id=ids[n]?:continue;val base=File(ProjectStore.storagePath(this@MainActivity),projectId);val path={key:String->m.optString(key+"Path","")};nativeSetPbrTextures(id,path("albedo"),path("normal"),path("roughness"),path("ao"),path("height"));nativeSetPbrTiling(id,m.optDouble("uvTiling",1.0).toFloat())}}
    override fun onSurfaceChanged(gl:GL10?,w:Int,h:Int){nativeSurfaceChanged(w,h)}
    override fun onDrawFrame(gl:GL10?){val now=System.nanoTime();nativeRender(((now-last)/1e9).toFloat().coerceIn(0f,.1f));last=now}
   });renderMode=RENDERMODE_CONTINUOUSLY
   setOnTouchListener{_,e->when(e.actionMasked){
    MotionEvent.ACTION_DOWN->{x0=e.x;y0=e.y;downX=e.x;downY=e.y;touchMoved=false;activeAxis=if(!playing&&!terrainEdit&&gizmo)nativePickGizmoAxis(e.x,e.y)else 0;if(terrainEdit&&!playing){lastBrushX=e.x;lastBrushY=e.y;glView.queueEvent{nativeSetTerrainBrush(e.x,e.y,brushRadius,brushRaise)}};true}
    MotionEvent.ACTION_POINTER_DOWN->{oldDist=dist(e);x0=midX(e);y0=midY(e);true}
    MotionEvent.ACTION_MOVE->{if(terrainEdit&&!playing&&e.pointerCount==1){lastBrushX=e.x;lastBrushY=e.y;val moved=kotlin.math.hypot(e.x-downX,e.y-downY)>resources.displayMetrics.density*3;if(moved)touchMoved=true;glView.queueEvent{nativeSetTerrainBrush(e.x,e.y,brushRadius,brushRaise);if(moved)nativeSculptTerrain(e.x,e.y,if(brushRaise)brushStrength else -brushStrength)}}else if(e.pointerCount>=2){touchMoved=true;val d=dist(e);if(oldDist>0&&d>0){val factor=oldDist/d;val panX=midX(e)-x0;val panY=midY(e)-y0;queueEvent{nativeZoom(factor);nativePan(panX,panY)}};oldDist=d;x0=midX(e);y0=midY(e)}else{val totalX=e.x-downX;val totalY=e.y-downY;if(kotlin.math.hypot(totalX,totalY)>resources.displayMetrics.density*8)touchMoved=true;if(touchMoved){val dx=e.x-x0;val dy=e.y-y0;if(playing){queueEvent{nativePlayLook(dx,dy)}}else{if(activeAxis!=0)queueEvent{nativeDragGizmoAxis(activeAxis,dx,dy)}else queueEvent{nativeOrbit(dx,dy)}};x0=e.x;y0=e.y}};requestRender();true}
    MotionEvent.ACTION_UP->{if(!touchMoved&&e.pointerCount==1&&!terrainEdit){val hit=nativePickEntity(e.x,e.y);val name=ids.entries.firstOrNull{it.value==hit}?.key;if(name!=null)runOnUiThread{select(name)}};oldDist=0f;activeAxis=0;true}
    MotionEvent.ACTION_CANCEL->{oldDist=0f;activeAxis=0;true};else->true
   }}
  }
  private fun dist(e:MotionEvent):Float{if(e.pointerCount<2)return 0f;val x=e.getX(0)-e.getX(1);val y=e.getY(0)-e.getY(1);return kotlin.math.sqrt(x*x+y*y)}
  private fun midX(e:MotionEvent)=(e.getX(0)+e.getX(1))*.5f
  private fun midY(e:MotionEvent)=(e.getY(0)+e.getY(1))*.5f
 }
}