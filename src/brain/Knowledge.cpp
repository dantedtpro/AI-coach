#include "Knowledge.hpp"
#include "../util/Text.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace {

const std::vector<KbEntry>& entries() {
    static const std::vector<KbEntry> E = {

{"trig_overview", KbCat::Triggers, "Guia de triggers 2.2", "Triggers 2.2 overview",
 "trigger triggers guia lista overview tipos types categorias",
R"kb(Resumen de triggers 2.2:
- Move, Rotate, Scale: mueven, giran y escalan grupos.
- Alpha, Pulse, Color: cambian opacidad y color.
- Toggle: muestra u oculta un grupo.
- Spawn: activa otro grupo con delay y remapeo de IDs.
- Follow: copia el movimiento de otro grupo.
- Count, Pickup, Collision, Random: logica y contadores.
- Camera: zoom, encuadre fijo, offset, bordes.
- Area: efectos segun la posicion en pantalla.
- Gradient y Shader: efectos visuales.
Pregunta por uno concreto (por ejemplo "Move trigger") y te lo explico paso a paso.)kb",
R"kb(Triggers 2.2 at a glance:
- Move, Rotate, Scale: move, spin and resize groups.
- Alpha, Pulse, Color: change opacity and color.
- Toggle: show or hide a group.
- Spawn: fire another group with a delay and ID remapping.
- Follow: copy another group's movement.
- Count, Pickup, Collision, Random: logic and counters.
- Camera: zoom, static view, offset, edges.
- Area: effects based on screen position.
- Gradient and Shader: visual effects.
Ask about a specific one (for example "Move trigger") and I will walk you through it.)kb"},

{"trig_move", KbCat::Triggers, "Move trigger", "Move trigger",
 "trigger move mover movimiento lock target easing offset desplazar",
R"kb(Move trigger, paso a paso:
1) Agrupa los objetos a mover con un Group ID.
2) Coloca el trigger donde quieres que empiece el efecto.
3) Target Group ID: el grupo que se movera.
4) Move X / Y: distancia en unidades (1 bloque = 30 unidades).
5) Time (segundos) y Easing para suavizar.
6) Opciones utiles: Lock to Player X/Y (se mueve junto al jugador) y Target Mode (lleva el grupo a la posicion de otro grupo).
Por defecto se activa por Touch Triggered al pasar el jugador; si lo llamas con un Spawn trigger, activa Spawn Triggered.)kb",
R"kb(Move trigger, step by step:
1) Put the objects to move into a Group ID.
2) Place the trigger where the effect should start.
3) Target Group ID: the group that will move.
4) Move X / Y: distance in units (1 block = 30 units).
5) Time (seconds) and Easing to smooth it.
6) Useful options: Lock to Player X/Y (moves along with the player) and Target Mode (moves the group to another group's position).
By default it fires when the player passes it (Touch Triggered); if a Spawn trigger calls it, enable Spawn Triggered.)kb"},

{"trig_rotate", KbCat::Triggers, "Rotate trigger", "Rotate trigger",
 "trigger rotate rotar rotacion girar giro degrees grados center spin",
R"kb(Rotate trigger:
1) Target Group ID: el grupo a girar.
2) Center Group ID: el objeto o grupo alrededor del cual gira (si no hay centro, gira sobre si mismo).
3) Degrees y Times 360: cuanto gira (usa Times 360 para vueltas completas).
4) Time y Easing para la duracion y suavidad.
5) Lock Object Rotation evita que los objetos giren sobre su propio eje y solo orbiten el centro.
Truco: para engranajes y orbitas pon el centro en un objeto invisible.)kb",
R"kb(Rotate trigger:
1) Target Group ID: the group to rotate.
2) Center Group ID: the object or group it rotates around (without a center it spins in place).
3) Degrees and Times 360: how far it turns (use Times 360 for full turns).
4) Time and Easing for duration and smoothness.
5) Lock Object Rotation keeps objects from spinning on their own axis so they only orbit the center.
Tip: for gears and orbits, put the center on an invisible object.)kb"},

{"trig_scale", KbCat::Triggers, "Scale trigger", "Scale trigger",
 "trigger scale escalar escala tamano size agrandar achicar",
R"kb(Scale trigger (2.2):
1) Target Group ID: el grupo a escalar.
2) Center ID: el punto desde el que crece o se encoge.
3) Scale X / Y: multiplicadores (1.0 = tamano actual).
4) Time y Easing para animarlo.
Util para pulsos de ritmo, apariciones (de 0 a 1) y efectos de zoom en decoracion.)kb",
R"kb(Scale trigger (2.2):
1) Target Group ID: the group to scale.
2) Center ID: the point it grows or shrinks from.
3) Scale X / Y: multipliers (1.0 = current size).
4) Time and Easing to animate it.
Great for beat pulses, pop-in effects (0 to 1) and zoom-like decoration.)kb"},

{"trig_color", KbCat::Triggers, "Alpha, Pulse y Color", "Alpha, Pulse and Color",
 "trigger alpha pulse color pulso opacidad opacity fade fundido hue hsv channel canal blending copy",
R"kb(Alpha: Group ID + Opacity (0 a 1) + Time. Sirve para aparecer o desaparecer decoracion.
Pulse: elige un Color ID o un Group ID, un color (RGB o HSV) y Fade In / Hold / Fade Out. Ideal para sincronizar con el beat; usa Main Only o Detail Only si solo quieres afectar un tipo de color.
Color trigger: cambia un canal de color con el tiempo; puedes activar Blending, ajustar Opacity y copiar otro canal con Copy Color ID (con HSV para variar tono y brillo).
Regla: cambia colores con Color trigger y usa Pulse solo para destellos cortos.)kb",
R"kb(Alpha: Group ID + Opacity (0 to 1) + Time. Use it to fade decoration in or out.
Pulse: pick a Color ID or Group ID, a color (RGB or HSV) and Fade In / Hold / Fade Out. Perfect for syncing to the beat; use Main Only or Detail Only to affect just one color type.
Color trigger: changes a color channel over time; you can enable Blending, set Opacity and copy another channel with Copy Color ID (with HSV to shift hue and brightness).
Rule of thumb: use Color triggers for lasting changes and Pulse for short flashes.)kb"},

{"trig_toggle_spawn", KbCat::Triggers, "Toggle y Spawn", "Toggle and Spawn",
 "trigger toggle spawn activar desactivar remap delay ordered loop bucle ids touch multi triggered",
R"kb(Toggle: Group ID + Activate Group (on/off). Muestra, oculta y activa o desactiva grupos (los objetos ocultos tambien dejan de colisionar).
Spawn: dispara un grupo de triggers. Opciones: Delay (espera), Remap IDs (reutiliza la misma secuencia con otros IDs, ideal para patrones repetidos) y Spawn Ordered (2.2) para respetar el orden.
Importante: los triggers que llama un Spawn deben tener Spawn Triggered activado, y los que se activan al pasar el jugador usan Touch Triggered. Multi Trigger permite que se active mas de una vez.
Para un loop: un Spawn que se llama a si mismo con un Delay pequeno.)kb",
R"kb(Toggle: Group ID + Activate Group (on/off). Shows, hides and enables or disables groups (hidden objects also stop colliding).
Spawn: fires a group of triggers. Options: Delay, Remap IDs (reuse the same sequence with different IDs, great for repeated patterns) and Spawn Ordered (2.2) to keep the order.
Important: triggers called by a Spawn need Spawn Triggered enabled, while ones fired when the player passes use Touch Triggered. Multi Trigger lets it fire more than once.
For a loop: a Spawn trigger that calls itself with a small Delay.)kb"},

{"trig_follow", KbCat::Triggers, "Follow trigger", "Follow trigger",
 "trigger follow seguir player parallax copiar movimiento xmod ymod",
R"kb(Follow trigger: hace que el Target Group copie el movimiento de otro grupo (Follow Group ID).
- X Mod / Y Mod: cuanto del movimiento copia (0.5 = la mitad).
- Time: cuanto dura el seguimiento.
Follow Player Y hace que un grupo siga la altura del jugador.
Para parallax: mueve capas de fondo con Move (Lock to Player X) o con Follow usando mods distintos por capa, mas lento cuanto mas lejos.)kb",
R"kb(Follow trigger: makes the Target Group copy another group's movement (Follow Group ID).
- X Mod / Y Mod: how much of the movement it copies (0.5 = half).
- Time: how long it follows.
Follow Player Y makes a group track the player's height.
For parallax: move background layers with Move (Lock to Player X) or with Follow using different mods per layer, slower the farther away.)kb"},

{"trig_logic", KbCat::Triggers, "Count, Pickup, Collision, Random", "Count, Pickup, Collision, Random",
 "trigger count pickup collision collide contador item counter logica logic random chance sequence instant block puntos score vida",
R"kb(Logica en 2.2:
- Pickup: suma o modifica un Item ID (por ejemplo al tocar una moneda).
- Count / Instant Count: cuando un Item ID llega a un valor, activa un grupo.
- Collision Block (A y B) + Collision trigger: activa un grupo cuando dos bloques se tocan o el jugador toca un bloque; Instant Collision lo evalua al instante.
- Random: Chance % entre dos grupos; Advanced Random y Sequence para varias opciones o un orden.
Ejemplo de contador: Pickup suma 1 al Item 1 cada vez, Count lo compara con 5 y activa un Toggle.)kb",
R"kb(Logic in 2.2:
- Pickup: adds to or changes an Item ID (for example when touching a coin).
- Count / Instant Count: when an Item ID reaches a value, activate a group.
- Collision Block (A and B) + Collision trigger: activates a group when two blocks touch or the player touches a block; Instant Collision checks it instantly.
- Random: Chance % between two groups; Advanced Random and Sequence handle several options or an order.
Counter example: Pickup adds 1 to Item 1 each time, Count compares it with 5 and fires a Toggle.)kb"},

{"trig_camera", KbCat::Triggers, "Triggers de camara", "Camera triggers",
 "trigger camera camara zoom static estatica offset edge borde guide shake temblor encuadre",
R"kb(Camera triggers (2.2):
- Camera Zoom: acerca o aleja la vista.
- Camera Static: fija la camara sobre un grupo; Camera Offset la desplaza.
- Camera Edge: bloquea un borde de la pantalla.
- Camera Mode (Free): permite mover la camara libremente.
- Camera Rotate: gira la vista.
- Camera Guide: ayuda a previsualizar la camara en el editor.
- Shake: temblor con Strength, Interval y Duration.
Consejo: usa Easing y tiempos suaves; los cambios bruscos de camara perjudican la legibilidad del gameplay.)kb",
R"kb(Camera triggers (2.2):
- Camera Zoom: zoom in or out.
- Camera Static: locks the camera on a group; Camera Offset shifts it.
- Camera Edge: locks a screen edge.
- Camera Mode (Free): lets the camera move freely.
- Camera Rotate: rotates the view.
- Camera Guide: helps preview the camera in the editor.
- Shake: screen shake with Strength, Interval and Duration.
Tip: use Easing and smooth timings; abrupt camera changes hurt gameplay readability.)kb"},

{"trig_area", KbCat::Triggers, "Area triggers", "Area triggers",
 "trigger area effect efecto effects ids pantalla screen edit tint fade",
R"kb(Area triggers (2.2): aplican un efecto segun donde esta cada objeto en la pantalla (por ejemplo, mas movimiento cerca del borde). Hay Area Move, Rotate, Scale, Fade y Tint, y versiones Edit para cambiar los parametros despues.
Uso basico: asigna un Effect ID a los objetos, crea el Area trigger con ese Effect ID y el Target Group, elige el efecto y la zona. Son muy eficientes para efectos de entrada y salida de decoracion sin cientos de triggers.)kb",
R"kb(Area triggers (2.2): apply an effect depending on where each object is on screen (for example, more movement near the edge). There are Area Move, Rotate, Scale, Fade and Tint, plus Edit versions to change parameters later.
Basic use: give the objects an Effect ID, create the Area trigger with that Effect ID and Target Group, then pick the effect and the zone. They are very efficient for enter and exit effects without hundreds of triggers.)kb"},

{"trig_visual", KbCat::Triggers, "Gradient y Shader", "Gradient and Shader",
 "trigger gradient shader gradiente shockwave shockline glitch chromatic pixelate blur sepia grayscale invert hue efectos visuales",
R"kb(Gradient trigger (2.2): crea degradados mezclando canales de color en cuatro direcciones (Up, Down, Left, Right) con un Gradient ID y una capa Z.
Shader triggers: efectos de pantalla completa como Shockwave, Shockline, Glitch, Chromatic, Pixelate, Radial Blur, Motion Blur, Grayscale, Sepia, Invert Color y Hue.
Advertencia: los shaders pueden bajar mucho los FPS en equipos modestos; usalos en momentos puntuales y prueba con LDM.)kb",
R"kb(Gradient trigger (2.2): builds gradients by blending color channels in four directions (Up, Down, Left, Right) with a Gradient ID and a Z layer.
Shader triggers: full-screen effects such as Shockwave, Shockline, Glitch, Chromatic, Pixelate, Radial Blur, Motion Blur, Grayscale, Sepia, Invert Color and Hue.
Warning: shaders can drop FPS a lot on modest PCs; use them at key moments and test with LDM.)kb"},

{"trig_audio_time", KbCat::Triggers, "Song, SFX y Time Warp", "Song, SFX and Time Warp",
 "trigger song sfx sound audio sonido efecto timewarp time warp reverse reversa cancion volumen volume",
R"kb(Song trigger: cambia o reinicia la musica en medio del nivel (Song ID, Start Offset, Volume, Fade). Edit SFX modifica un sonido ya reproducido.
SFX trigger: reproduce un efecto por ID, con Volume, Pitch y Pan; puede ser repetible.
Time Warp: acelera o ralentiza todo el juego, incluida la musica.
Reverse: invierte la direccion del gameplay.
Ojo: Time Warp y Reverse cambian mucho la dificultad, prueba muchas veces antes de publicar.)kb",
R"kb(Song trigger: changes or restarts the music mid-level (Song ID, Start Offset, Volume, Fade). Edit SFX modifies a sound that is already playing.
SFX trigger: plays a sound effect by ID with Volume, Pitch and Pan; it can be repeatable.
Time Warp: speeds up or slows down the whole game, including music.
Reverse: flips the gameplay direction.
Note: Time Warp and Reverse change difficulty a lot, so playtest many times before publishing.)kb"},

{"deco_start", KbCat::Deco, "Decorar desde cero", "Decorating from scratch",
 "decorar decoro decorando decoracion deco decorate decorating decoration decorer dekoriere deko empezar scratch cero beginner principiante aprender",
R"kb(Guia para decorar desde cero:
1) Termina primero el gameplay; decorar sobre un layout incompleto es perder tiempo.
2) Estructura: arma formas con bloques base, pendientes y pilares; evita cuadrados planos.
3) Capas: fondo (BG), medio (MG) y frente (FG), cada una con su Z Layer.
4) Color: 2 o 3 tonos principales y un acento, con fondo oscuro y bloques de juego claros para que se lea.
5) Detalle: bordes, sombras suaves con negro de baja opacidad y luces con Blending.
6) Movimiento: Move/Follow para parallax y Pulse al ritmo de la musica.
7) Optimiza: marca decoracion como High Detail y prueba con LDM.
Practica copiando un estilo en un trozo pequeno antes de hacer todo el nivel.)kb",
R"kb(Guide to decorating from scratch:
1) Finish the gameplay first; decorating an unfinished layout wastes time.
2) Structure: build shapes with base blocks, slopes and pillars; avoid flat squares.
3) Layers: background (BG), middle (MG) and foreground (FG), each on its own Z Layer.
4) Color: 2 or 3 main hues plus an accent, dark background and lighter gameplay blocks so it stays readable.
5) Detail: outlines, soft shadows with low-opacity black and lights with Blending.
6) Motion: Move/Follow for parallax and Pulse on the music's beat.
7) Optimize: mark decoration as High Detail and test with LDM.
Practice by copying a style on a small section before doing the whole level.)kb"},

{"deco_color", KbCat::Deco, "Teoria del color", "Color theory",
 "color colores paleta palette contraste contrast armonia harmony saturacion saturation hue tono brillo value",
R"kb(Teoria del color para niveles:
- Limita la paleta: 2 o 3 colores base y un acento.
- Contraste: fondo oscuro y desaturado, bloques de juego mas claros; el jugador siempre debe leer los obstaculos.
- Sombras hacia azul o violeta y luces hacia amarillo o cyan.
- Usa canales de color y Copy Color con HSV para derivar tonos sin crear canales nuevos.
- Cambia de paleta en los drops con Color triggers para marcar el ritmo.
- Evita saturar todo: deja zonas calmadas para que los destellos destaquen.)kb",
R"kb(Color theory for levels:
- Limit the palette: 2 or 3 base colors plus an accent.
- Contrast: dark desaturated background, lighter gameplay blocks; the player must always read the obstacles.
- Shadows toward blue or purple and highlights toward yellow or cyan.
- Use color channels and Copy Color with HSV to derive shades without making new channels.
- Switch palettes at drops with Color triggers to mark the rhythm.
- Do not saturate everything: leave calm areas so flashes stand out.)kb"},

{"deco_glow_layers", KbCat::Deco, "Blending, glow y Z layers", "Blending, glow and Z layers",
 "blending glow brillo luz light sombra shadow z layer layers capa capas order zorder zlayer profundidad depth",
R"kb(Blending: un canal de color con Blending suma luz sobre lo que hay detras; es la base de brillos, luces y particulas. Usalo con opacidad baja y evita taparlo todo, porque muchos objetos con blending pueden costar rendimiento.
Z Layer: decide que objeto se dibuja encima. Las capas B estan detras del jugador y las T delante. Z Order ordena dentro de una misma capa.
Receta de bloque: base solida, borde mas claro, sombra interna con negro de baja opacidad y un glow con Blending por encima.)kb",
R"kb(Blending: a color channel with Blending adds light on top of what is behind it; it is the basis for glows, lights and particles. Use it at low opacity and avoid covering everything, since many blending objects can cost performance.
Z Layer: decides which object draws on top. B layers sit behind the player and T layers in front. Z Order sorts within the same layer.
Block recipe: solid base, lighter outline, inner shadow with low-opacity black and a Blending glow on top.)kb"},

{"deco_bg", KbCat::Deco, "Fondos, parallax y aire", "Backgrounds, parallax and air deco",
 "background fondo bg parallax mg foreground primer plano air aire particulas particles profundidad silhouette siluetas",
R"kb(Fondos con profundidad:
- Usa 3 o mas capas (lejos, medio, cerca) y muevelas a distinta velocidad: mas lento cuanto mas lejos (Move con Lock to Player X o Follow con X Mod distinto).
- Lejos: formas grandes, desenfocadas y poco saturadas. Cerca: mas detalle y contraste.
- Aire (air deco): particulas pequenas con Blending y baja opacidad, o objetos flotantes que se mueven lento.
- Primer plano (FG): siluetas oscuras en los bordes para enmarcar la pantalla, sin tapar el gameplay.)kb",
R"kb(Backgrounds with depth:
- Use 3 or more layers (far, mid, near) and move them at different speeds: slower the farther away (Move with Lock to Player X or Follow with a different X Mod).
- Far: big, blurry, low-saturation shapes. Near: more detail and contrast.
- Air deco: small particles with Blending and low opacity, or slow floating objects.
- Foreground (FG): dark silhouettes at the edges to frame the screen without covering gameplay.)kb"},

{"deco_perf", KbCat::Deco, "Optimizar y reducir lag", "Optimizing and reducing lag",
 "lag ldm optimizar optimize rendimiento performance fps objetos objects detail high detail lento slow",
R"kb(Reducir lag en tu nivel:
1) Marca la decoracion como High Detail: desaparece en Low Detail Mode.
2) Menos objetos visibles a la vez; reutiliza con grupos y Spawn en vez de duplicar.
3) Evita pantallas llenas de objetos con Blending o alta opacidad.
4) Limita triggers activos al mismo tiempo (muchos Move/Pulse simultaneos pesan).
5) Usa Area triggers y efectos de entrada/salida en lugar de mover todo a la vez.
6) Shaders y camaras con moderacion.
7) Prueba con LDM y en un equipo modesto; mide con el contador de FPS.)kb",
R"kb(Reducing lag in your level:
1) Mark decoration as High Detail: it disappears in Low Detail Mode.
2) Fewer objects visible at once; reuse with groups and Spawn instead of duplicating.
3) Avoid screens full of Blending or high-opacity objects.
4) Limit triggers active at the same time (many simultaneous Move/Pulse are heavy).
5) Use Area triggers and enter/exit effects instead of moving everything at once.
6) Use shaders and camera effects sparingly.
7) Test with LDM and on a modest PC; watch the FPS counter.)kb"},

{"editor_basics", KbCat::Editor, "Editor: basico y atajos", "Editor: basics and shortcuts",
 "editor atajos hotkeys shortcuts controles copy paste undo basico basics duplicar swipe",
R"kb(Editor, lo esencial:
- Pestanas Build (colocar), Edit (mover, rotar, escalar, agrupar) y Delete.
- Swipe selecciona varios objetos arrastrando; Free Move los mueve sin cuadricula.
- Atajos comunes en PC: Ctrl+C copiar, Ctrl+V pegar, Ctrl+Z deshacer.
- Usa Copy+Paste y los modos de duplicar para repetir secciones.
- Guarda con frecuencia y haz copias del nivel antes de cambios grandes.
- Usa Editor Layers para separar gameplay, deco y triggers.)kb",
R"kb(Editor essentials:
- Build tab (place), Edit tab (move, rotate, scale, group) and Delete tab.
- Swipe selects many objects by dragging; Free Move moves them off-grid.
- Common PC shortcuts: Ctrl+C copy, Ctrl+V paste, Ctrl+Z undo.
- Use Copy+Paste and duplicate modes to repeat sections.
- Save often and make a copy of the level before big changes.
- Use Editor Layers to separate gameplay, deco and triggers.)kb"},

{"editor_groups", KbCat::Editor, "Grupos, canales y organizacion", "Groups, channels and organization",
 "grupos group groups canal channel ids parent organizar organize link vincular",
R"kb(Organizacion en el editor:
- Group ID: etiqueta que permite que un trigger afecte a varios objetos a la vez.
- Group Parent: un objeto padre arrastra al resto en movimientos y rotaciones.
- Color Channels: canales que cambian el color de todos los objetos que los usan.
- Link Objects: une objetos para seleccionarlos y moverlos juntos.
Buenas practicas: reserva rangos de IDs (por ejemplo 1-100 fondo, 101-200 gameplay, 201-300 efectos) y anotalos para no pisarte.)kb",
R"kb(Organization in the editor:
- Group ID: a label that lets one trigger affect many objects at once.
- Group Parent: a parent object drags the rest along in moves and rotations.
- Color Channels: channels that recolor every object that uses them.
- Link Objects: joins objects so you can select and move them together.
Good practice: reserve ID ranges (for example 1-100 background, 101-200 gameplay, 201-300 effects) and write them down so you do not collide.)kb"},

{"editor_gameplay", KbCat::Editor, "Diseno de gameplay", "Gameplay design",
 "gameplay diseno design layout dificultad difficulty fair justo ritmo rhythm legibilidad readability",
R"kb(Diseno de gameplay:
- Sincroniza los clicks con la musica: el ritmo guia al jugador.
- Mantiene consistencia: patrones claros y una dificultad que sube de forma gradual.
- Evita flukes y saltos que dependan de la suerte.
- Legibilidad primero: nada de deco que oculte el obstaculo.
- Alterna tension y descansos y varia los modos de juego sin abusar.
- Prueba en practica y a velocidad normal, y pide a otras personas que lo jueguen para detectar partes injustas.)kb",
R"kb(Gameplay design:
- Sync clicks to the music: rhythm guides the player.
- Stay consistent: clear patterns and difficulty that ramps gradually.
- Avoid flukes and luck-based jumps.
- Readability first: no decoration that hides the obstacle.
- Alternate tension and rest, and vary gamemodes without overdoing it.
- Test in practice and at normal speed, and have other people play it to find unfair parts.)kb"},

{"editor_publish", KbCat::Editor, "Publicar y pedir rate", "Publishing and rating",
 "publicar publish subir upload verificar verify rate rated rating feature featured estrellas stars",
R"kb(Publicar un nivel:
1) Debes completarlo tu mismo en el editor (verificar) antes de subirlo.
2) Pon un buen nombre, descripcion y cancion; elige si es copiable.
3) El rate lo deciden los moderadores de Geometry Dash y RobTop; no hay forma garantizada de conseguirlo.
Para aumentar tus opciones: pule el gameplay y la deco, optimiza, ten un buen video o preview y comparte el nivel con la comunidad.)kb",
R"kb(Publishing a level:
1) You must beat it yourself in the editor (verify) before uploading.
2) Pick a good name, description and song; choose whether it is copyable.
3) Rating is decided by Geometry Dash moderators and RobTop; there is no guaranteed way to get it.
To improve your chances: polish gameplay and deco, optimize, have a good video or preview and share the level with the community.)kb"},

{"game_settings", KbCat::Game, "Ajustes del juego", "Game settings",
 "ajustes settings opciones options vsync fps smooth ldm video graphics graficos pantalla resolucion retry",
R"kb(Ajustes utiles (menu Options):
- Video: resolucion, pantalla completa y VSync (si ves tearing, activalo).
- Gameplay: Low Detail Mode (oculta decoracion marcada como High Detail), Smooth Fix y reintento automatico.
- Si el juego va lento: baja la resolucion, activa LDM y cierra programas pesados.
- Desfase de audio o de input: revisa las opciones de audio y, si hace falta, ajusta el offset.
Los nombres exactos pueden variar segun la version; si no encuentras una opcion, dime cual buscas.)kb",
R"kb(Useful settings (Options menu):
- Video: resolution, fullscreen and VSync (enable it if you see tearing).
- Gameplay: Low Detail Mode (hides decoration marked High Detail), Smooth Fix and auto-retry.
- If the game runs slowly: lower the resolution, enable LDM and close heavy programs.
- Audio or input desync: check the audio options and adjust the offset if needed.
Exact names can vary by version; if you cannot find an option, tell me which one you want.)kb"},

{"game_icons", KbCat::Game, "Iconos y desbloqueables", "Icons and unlocks",
 "iconos icons icon unlock desbloquear vault shop tienda gauntlet chest cofres diamantes diamonds orbs orbes logros achievements",
R"kb(Formas de desbloquear iconos y extras:
- Logros (Achievements) y completar niveles con monedas.
- Tiendas: Shopkeeper, Secret Shop, Community Shop y Mechanic (se pagan con orbes o diamantes segun la tienda).
- Cofres (Chests) y misiones diarias.
- Gauntlets y Map Packs dan recompensas al completarlos.
- Vaults y codigos: son limitados y cambian; consulta la GD Wiki para los actuales.)kb",
R"kb(Ways to unlock icons and extras:
- Achievements and completing levels with coins.
- Shops: Shopkeeper, Secret Shop, Community Shop and Mechanic (paid with orbs or diamonds depending on the shop).
- Chests and daily quests.
- Gauntlets and Map Packs reward you when completed.
- Vaults and codes: limited and they change; check the GD Wiki for current ones.)kb"},

{"game_official", KbCat::Game, "Niveles oficiales", "Official levels",
 "oficiales official stereo madness clubstep deadlocked dash theory everything niveles principales polargeist",
R"kb(Los 22 niveles oficiales de GD 2.2, en orden: Stereo Madness, Back on Track, Polargeist, Dry Out, Base After Base, Cant Let Go, Jumper, Time Machine, Cycles, xStep, Clutterfunk, Theory of Everything, Electroman Adventures, Clubstep, Electrodynamix, Hexagon Force, Blast Processing, Theory of Everything 2, Geometrical Dominator, Deadlocked, Fingerdash y Dash.
Los Demons oficiales son Clubstep, Theory of Everything 2 y Deadlocked.)kb",
R"kb(The 22 official levels in GD 2.2, in order: Stereo Madness, Back on Track, Polargeist, Dry Out, Base After Base, Cant Let Go, Jumper, Time Machine, Cycles, xStep, Clutterfunk, Theory of Everything, Electroman Adventures, Clubstep, Electrodynamix, Hexagon Force, Blast Processing, Theory of Everything 2, Geometrical Dominator, Deadlocked, Fingerdash and Dash.
The official Demons are Clubstep, Theory of Everything 2 and Deadlocked.)kb"},

{"practice_method", KbCat::Practice, "Como practicar un nivel", "How to practice a level",
 "practica practice practicar mejorar improve entrenar train consistencia consistency checkpoints segmentos tips consejos entrenamiento dicas pratica conseils entrainement uebungstipps training",
R"kb(Metodo de practica:
1) Divide el nivel en secciones y domina cada una por separado en Practice Mode.
2) Aprende el ritmo de clicks ligado a la musica antes de buscar velocidad.
3) Usa checkpoints en puntos de descanso, no dentro de las partes dificiles.
4) Cuando una parte sale, enlazala con la siguiente y despues haz runs completos.
5) Registra tu progreso (mejor % y donde mueres) y repasa los puntos de muerte.
6) Sesiones cortas y concentradas rinden mas que horas de rabia; descansa cuando fallas por cansancio.
7) Cuida la consistencia: lo importante es repetir la parte bien muchas veces seguidas.)kb",
R"kb(Practice method:
1) Split the level into sections and master each one separately in Practice Mode.
2) Learn the click rhythm tied to the music before chasing speed.
3) Place checkpoints at rest points, not inside the hard parts.
4) When a part works, link it with the next and then do full runs.
5) Track your progress (best % and where you die) and review your death points.
6) Short focused sessions beat hours of frustration; rest when you fail from fatigue.
7) Aim for consistency: repeat the part correctly many times in a row.)kb"},

{"practice_nerves", KbCat::Practice, "Controlar los nervios", "Handling nerves",
 "nervios nerves nervous ansiedad calma calm respiracion breathing choke final end presion pressure estres stress miedo tension nervos nervoes kontrollieren",
R"kb(Controlar los nervios en runs largos:
- Respira lento: inhala 4 segundos, exhala 6, antes de cada intento.
- Practica los finales: haz muchas repeticiones desde el 70-100% para que el final te resulte rutina.
- No mires el porcentaje; enfocate en el siguiente patron.
- Calienta con un nivel mas facil antes de intentarlo.
- Si fallas por tension, para 5 minutos; no fuerces con cansancio.
- Aceptar el fallo reduce la presion: cada intento es practica, no un examen.)kb",
R"kb(Handling nerves on long runs:
- Breathe slowly: inhale 4 seconds, exhale 6, before each attempt.
- Practice endings: do many reps from 70-100% so the finish feels routine.
- Do not watch the percentage; focus on the next pattern.
- Warm up on an easier level first.
- If you fail from tension, take a 5 minute break; do not force it when tired.
- Accepting failure lowers pressure: every attempt is practice, not an exam.)kb"},

{"practice_progress", KbCat::Practice, "Como progresar en dificultad", "How to progress in difficulty",
 "progresion progression progress subir climb hardest siguiente escalon skillset skills habilidades mejorar improve dificultad crecer",
R"kb(Progresar sin quemarte:
- Sube de dificultad en escalones pequenos; completa 3 a 5 niveles de un tier antes de pasar al siguiente.
- Combina niveles de tu limite con otros mas faciles para mantener consistencia.
- Cubre habilidades variadas: wave, ship, ball, UFO, swing, robot, spider, duals y memoria.
- Usa las listas (GDDL, AREDL, Pointercrate) para elegir niveles cercanos a tu hardest y con buen disfrute.
- Analiza donde mueres: si es timing, memoria o nervios, y entrena eso especificamente.
En la pestana Descubrir te propongo niveles reales segun tu hardest.)kb",
R"kb(Progressing without burning out:
- Step up in small increments; beat 3 to 5 levels of a tier before moving on.
- Mix levels at your limit with easier ones to keep consistency.
- Cover varied skills: wave, ship, ball, UFO, swing, robot, spider, duals and memory.
- Use the lists (GDDL, AREDL, Pointercrate) to pick levels near your hardest with good enjoyment.
- Analyze where you die: timing, memory or nerves, and train that specifically.
In the Discover tab I suggest real levels based on your hardest.)kb"},

{"practice_gamemodes", KbCat::Practice, "Modos de juego y habilidades", "Gamemodes and skills",
 "wave ship ufo swing ball robot spider cube dual 2p onda nave ovni arana columpio duals flow timings",
R"kb(Modos y como entrenarlos:
- Wave: control fino; entrena pasillos estrechos y spam con ritmo constante.
- Ship y UFO: ajusta la altura con toques cortos; practica fly recto y cambios de altura.
- Ball: el timing del cambio de gravedad; practica secuencias de clicks consistentes.
- Swing: igual que la wave pero con cambio de gravedad; enfocate en el ritmo.
- Robot y Spider: salto y teletransporte, dependen de la memoria y los saltos precisos.
- Dual y 2P: concentra la atencion en un icono y deja que el otro siga el ritmo.
Para entrenar un modo concreto, pideme niveles con esa habilidad (por ejemplo "nivel de wave").)kb",
R"kb(Gamemodes and how to train them:
- Wave: fine control; practice narrow corridors and steady-rhythm spam.
- Ship and UFO: adjust height with short taps; practice straight fly and height changes.
- Ball: gravity-flip timing; practice consistent click sequences.
- Swing: like wave but with gravity flips; focus on rhythm.
- Robot and Spider: jump and teleport, they rely on memory and precise jumps.
- Dual and 2P: focus on one icon and let the other follow the rhythm.
To train a specific mode, ask me for levels with that skill (for example "a wave level").)kb"},

{"com_lists", KbCat::Community, "AREDL, Pointercrate y GDDL", "AREDL, Pointercrate and GDDL",
 "aredl gddl pointercrate demonlist demon list ranking tier tiers lista listas puntos points enjoyment disfrute",
R"kb(Las listas de la comunidad:
- Pointercrate Demon List: ranking de los demons mas dificiles. Main list top 75, extendida hasta el 150 y despues legacy.
- AREDL (All Rated Extreme Demons List): ordena todos los Extreme Demons con rate segun dificultad, con sistema de puntos.
- GDDL (Geometry Dash Demon Ladder): tiers de dificultad (1 a 35) votados por la comunidad, con puntuacion de disfrute.
Sirven para elegir el siguiente nivel: busca niveles cercanos a tu hardest. Los datos vienen de sus APIs publicas y pueden cambiar con el tiempo.)kb",
R"kb(Community lists:
- Pointercrate Demon List: ranking of the hardest demons. Main list top 75, extended up to 150, then legacy.
- AREDL (All Rated Extreme Demons List): ranks every rated Extreme Demon by difficulty with a points system.
- GDDL (Geometry Dash Demon Ladder): community-voted difficulty tiers (1 to 35) with enjoyment ratings.
They help pick your next level: look for ones near your hardest. Data comes from their public APIs and can change over time.)kb"},

{"com_glossary", KbCat::Community, "Glosario de GD", "GD glossary",
 "glosario glossary termino term significa means jerga slang learny memory nong megacollab predrop drop sync verifier victor fluke choke chokepoint hardest",
R"kb(Jerga de GD:
- Hardest: el nivel mas dificil que completaste.
- Verifier: quien completo el nivel primero (verifico). Victor: quien lo completo despues.
- Fluke: parte que se pasa por suerte. Choke / chokepoint: parte donde se muere mucho.
- Consistencia: capacidad de pasar una parte de forma estable.
- Learny / memory: nivel o parte que depende de memorizar.
- Drop: momento mas intenso de la musica. Predrop: justo antes.
- Sync: gameplay o deco ajustados a la musica.
- Megacollab: nivel hecho por muchos creadores.
- NONG: nivel con la cancion original reemplazada.
- Deco: decoracion. LDM: modo de bajo detalle. GP: gameplay.)kb",
R"kb(GD slang:
- Hardest: the hardest level you have completed.
- Verifier: whoever beat the level first (verified it). Victor: someone who beat it afterwards.
- Fluke: a part you pass by luck. Choke / chokepoint: a part where you die a lot.
- Consistency: how reliably you can clear a part.
- Learny / memory: a level or part that depends on memorizing.
- Drop: the most intense moment of the music. Predrop: right before it.
- Sync: gameplay or deco tied to the music.
- Megacollab: a level made by many creators.
- NONG: a level with its original song replaced.
- Deco: decoration. LDM: low detail mode. GP: gameplay.)kb"},

{"com_songs", KbCat::Community, "Canciones y Newgrounds", "Songs and Newgrounds",
 "cancion canciones song songs musica music newgrounds ng jukebox bpm artista artist library libreria elegir pick musique musica waehlen escolher choisir",
R"kb(Canciones para niveles:
- En el editor ve a Level Settings y usa el Song ID de Newgrounds, o la Music Library de 2.2 con canciones y SFX de artistas.
- Elige temas con beat claro, drops marcados y estructura (intro, build, drop) para que se pueda sincronizar.
- Comprueba el BPM y que el artista permita el uso en juegos.
- Los NONG reemplazan la musica original; mods como Jukebox ayudan a gestionarlos.
Para ideas: busca en el portal de audio de Newgrounds por genero (dubstep, drum and bass, electro) y ordena por popularidad o fecha.)kb",
R"kb(Songs for levels:
- In the editor go to Level Settings and use the Newgrounds Song ID, or the 2.2 Music Library with artist songs and SFX.
- Choose tracks with a clear beat, marked drops and structure (intro, build, drop) so you can sync.
- Check the BPM and that the artist allows use in games.
- NONGs replace the original music; mods like Jukebox help manage them.
For ideas: browse the Newgrounds audio portal by genre (dubstep, drum and bass, electro) and sort by popularity or date.)kb"},

    };
    return E;
}

struct Index {
    std::vector<std::vector<std::string>> kw;   // per entry
    std::map<std::string, float> idf;
};

const Index& index() {
    static const Index I = [] {
        Index ix;
        std::map<std::string, int> df;
        for (const auto& e : entries()) {
            std::set<std::string> uniq;
            for (auto& t : txt::tokens(e.keywords)) uniq.insert(t);
            ix.kw.emplace_back(uniq.begin(), uniq.end());
            for (auto& t : uniq) df[t]++;
        }
        float n = static_cast<float>(entries().size());
        for (auto& [k, v] : df) ix.idf[k] = std::log(1.f + n / static_cast<float>(v));
        return ix;
    }();
    return I;
}

} // namespace

namespace kb {

const std::vector<KbEntry>& all() { return entries(); }

std::vector<const KbEntry*> byCat(KbCat cat) {
    std::vector<const KbEntry*> r;
    for (auto& e : entries()) if (e.cat == cat) r.push_back(&e);
    return r;
}

const KbEntry* find(std::string_view id) {
    for (auto& e : entries()) if (id == e.id) return &e;
    return nullptr;
}

std::vector<KbHit> search(const std::vector<std::string>& q, size_t maxHits) {
    const Index& ix = index();
    std::set<std::string> qs(q.begin(), q.end());
    std::vector<KbHit> hits;
    const auto& E = entries();
    for (size_t i = 0; i < E.size(); ++i) {
        float score = 0.f;
        for (const auto& t : qs) {
            float best = 0.f;
            for (const auto& k : ix.kw[i]) {
                float w = 0.f;
                if (k == t) w = 1.f;
                else if (t.size() >= 4 && k.size() >= 4 && (txt::startsWith(k, t) || txt::startsWith(t, k))) w = 0.6f;
                if (w > 0.f) best = std::max(best, w * ix.idf.at(k));
            }
            score += best;
        }
        if (score > 0.f) hits.push_back({&E[i], score});
    }
    // A bare "trigger" question (no specific trigger named) should land on the overview.
    if (qs.count("trigger") || qs.count("triggers")) {
        float top = 0.f;
        for (auto& h : hits) top = std::max(top, h.score);
        if (top < 2.5f) {
            const KbEntry* ov = nullptr;
            for (auto& e : E) if (std::string(e.id) == "trig_overview") { ov = &e; break; }
            bool found = false;
            for (auto& h : hits) if (h.entry == ov && ov) { h.score = 3.f; found = true; }
            if (!found && ov) hits.push_back({ov, 3.f});
        }
    }
    std::sort(hits.begin(), hits.end(), [](const KbHit& a, const KbHit& b) { return a.score > b.score; });
    if (hits.size() > maxHits) hits.resize(maxHits);
    return hits;
}

const char* title(const KbEntry& e, Lang l) { return l == Lang::ES ? e.titleEs : e.titleEn; }
const char* body(const KbEntry& e, Lang l) { return l == Lang::ES ? e.es : e.en; }

} // namespace kb
