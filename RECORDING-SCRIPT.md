# JAPOW: Spoken Recording Script

Read it or riff from it. Lines in quotes are things to say. `[ON SCREEN: ...]` is what's on screen at that moment. Anything in *[brackets]* is for you to fill in or react to live.

Platform: Windows PC / Xbox, built with Devin on a Windows VM with an NVIDIA T4 GPU and the XBOX Development plugin, played with an Xbox controller.

Pairs with the workshop guide `WORKSHOP.md` (copy-paste prompts, checkpoints) and the master prompt `PROMPT.md`.

---

## 1. Hook / Cold Open

[ON SCREEN: Black. Then the Hokkaido birch face-shot frame: orange shell buried in blower spray, pale birch fading into mist.]

"I don't know how to build a video game."

"I do know what I want one to feel like. I want to be in Japan, chest deep in powder, in an orange jacket, with birch trees disappearing into the fog, and I want it to look like an old ski film someone shot on 16mm in 1998."

[ON SCREEN: Cut to the Abstract 7:24 frame: crossed-ski grab off a snow lip, Japanese village in the valley below.]

"I'm inspired by Jared Palmer. A few days ago he posted that he's working on a spiritual successor to SSX and Steep, in between meetings, built with Devin on their T4 GPU machines. And I thought, yeah. I want to do that. But skiing. Japan."

"And by the guy yelling at his computer while an AI tries to build his game. You know the one."

"My Devin credits reset tomorrow. So tomorrow I'm building JAPOW. And we're going to use the Xbox Devin thing."

[ON SCREEN: Title card mock if you have one, otherwise just the word JAPOW over the frame.]

---

## 2. The Vision

[ON SCREEN: Scroll slowly through the master prompt, stopping on "The vision".]

"JAPOW is EA Skate, but on skis. In Skate, the fun is in how you move, how you set up, how you land. Not mashing buttons. I want that, in backcountry powder. And like Skate, it's on the sticks."

"It's got the big-mountain scale of Steep. You pick a mountain. Niseko and Yotei, Asahidake, Rishiri, Tokachidake and Furano, Hakuba. Each one generated from what that place feels like."

"And the whole point is making a ski movie. A real one. Poor Boyz, Matchstick. Not a resort game with a leaderboard. You scout a line, ski it, film it, and cut it into a segment."

[ON SCREEN: The birch face-shot frame again.]

"The look is old-school 8mm and 16mm. Soft glow around the bright snow, grain, a tiny bit of gate weave, vignette. Everything cold and blue-white and flat. And then one burnt-orange jacket that just pops against the birch trees."

"Going for clean digital 4K is how you end up with something that looks like a tech demo. Film look is more cinematic. And since Devin's running this on a T4 GPU instead of a browser tab, it can actually do the fog, the snow particles, the tracks pressed into the snow, and a film shader on top."

[ON SCREEN: The Abstract 7:24 village frame.]

"This is the shot I keep coming back to. You hit a snow lip and below you there's a whole Japanese mountain village. Wooden houses, utility poles, cedar forest. I want those villages in the valley under the bowls. That's the signature."

[ON SCREEN: Optional mock or sketch of the title, or just describe it.]

"Opening the game, I want a sunrise film burn. Warm crimson and orange flaring across white snow, and it settles into a simple rising sun, Japan flag thing. Same burn between segment cuts."

"Touring mode. You strap on skins and walk up. That's real backcountry. But nobody wants to watch themselves walk uphill for ten minutes, so there's a turbo. Fast-forward, like a time-lapse in a ski film."

"And tricks. Real ones. Double corks, rodeos, mistys, switch, Japan grabs, mute, safety. Not canned animations. You wind up, pop, set the axis, grab, spot the landing."

[ON SCREEN: Hold up the Xbox controller, or show the controls section of the prompt.]

"Controller. Left stick is carving and weight, and walking when you're touring. Right stick is the pop, the cork, setting the axis, butters. Triggers are grabs and edge pressure. That's the starting idea. We'll see what actually feels good."

---

## 3. The Method: @poteto + devinworkshop.dev

[ON SCREEN: The @poteto post you linked, then the devinworkshop.dev homepage.]

"Most AI-built games feel like slop for the same reason. You type 'make me a sick ski game' and you get the average of every ski game. Grey boxes, default lighting, done."

"@poteto gave xQc a much better way to do this, and I'm following it."

[ON SCREEN: The "How we work" section of the prompt.]

"Fun part first, graphics later. If skiing powder isn't fun with placeholder art, no amount of film grain saves it."

"When the feel isn't settled, build five rough prototypes that are actually different from each other. I play them, I pick one."

"A debug menu. Sliders for gravity, powder drag, float, turn speed. I tune it while I play, hit copy values, and paste the numbers back. Way better than typing 'make it feel heavier' forty times."

"Use real game-dev words. Coyote time, momentum, inertia. If I know the word, I can say what I mean."

"Every correction gets saved as a rule, so I never have to say it twice."

"And proof. Bots play the game and try to break it. Every bug becomes a test. Nobody gets to say 'it works' without running it."

[ON SCREEN: The devinworkshop lab "Build a 3D game with several Devins in parallel".]

"Then there's devinworkshop.dev. There's a lab where one Devin sets up a 3D game, splits it into four systems, and starts a child Devin for each one on its own branch. Then it merges them, plays the game, and puts a recording in the pull request."

"I'm borrowing that. But only where the work actually splits, like snow, touring, terrain. @poteto's warning stands: don't throw a swarm at one bug."

---

## 4. The Setup & Model Choice

[ON SCREEN: GitHub, the empty japow repo.]

"Here's the repo. Basically empty, same idea as the workshop starters, where the repo only has skills and Devin writes everything else."

[ON SCREEN: Devin, Customize → Plugins, the XBOX Development plugin installed.]

"This is the Xbox Development plugin. It gives Devin skills for setting up the Xbox CLI, Visual Studio and the GDK, building, testing controller input, and cutting clips."

[ON SCREEN: New session composer, machine picker: Windows, NVIDIA T4 turned on.]

"And the machine. Windows, with the NVIDIA T4 turned on. That's the GPU Jared mentioned. 16 gigs."

"One thing to check: Devin's docs say Windows is available on a limited basis. If it's not in your picker, that's why. *[If it isn't there, say so on camera.]*"

[ON SCREEN: Xbox controller plugged in. Computer viewer → Game controllers menu.]

"My controller. The Computer viewer in the session can pass my controller through to Devin's machine, so I can actually play it there."

[ON SCREEN: .agents/skills/design/SKILL.md if committed, otherwise the Appendix A skill in the workshop guide.]

"A skill is a short note Devin reads every session. The design skill holds the film look, so every Devin working on this, including the child sessions, is aiming at the same thing."

[ON SCREEN: ski-tricks-database.json opened, scroll through a few rotations and grabs. If it isn't ready yet, say it's coming.]

"This is the tricks database. Rotations and grabs, written down properly. It goes into the repo as data/tricks-db.json. That way the trick detection, the scoring and the grab hand positions come from real freeskiing, not from Devin guessing what a double cork is."

[ON SCREEN: The two YouTube videos in tabs. Scrub Abstract to 7:24.]

"Two reference videos. Powder Skiing in Hokkaido by Joe Dickson, and Red Bull's Abstract. Devin can't watch YouTube like we do, so it downloads them and slices moments into frames, like a contact sheet. Then it can actually look at the snow, the turns, the grabs."

[ON SCREEN: The two reference frames.]

"And these two frames. The birch face-shot, and the village kicker."

[ON SCREEN: Devin's agent selector open in the message box.]

"Model. In the Devin web app you don't pick a raw model, you pick an agent. You've got Lite, Normal, Ultra, Fusion, and a couple of Cognition's own SWE previews. What shows up depends on your plan."

"Jared said he rageprompted a Diablo-like game with Devin and GPT-6.3 Astra. *[Check the picker on camera and say whether Astra shows up.]*"

"I'm going with *[Fusion / Ultra / whatever you pick]*. *[If Fusion:]* It's meant to get frontier-level results for less, and I've got a lot of phases to get through. *[If Ultra:]* It's the most capable one for hard tasks, and it costs more."

"I couldn't find anything saying which model the child sessions run on, so I'm not going to pretend I know."

---

## 5. Hitting Go / Workshop Walkthrough

### Phase 0: setup

[ON SCREEN: Pasting the Step 1 prompt from the workshop guide into Devin.]

"First prompt. I'm giving it the whole brief, but telling it: Phase 0 only, and plan first."

[ON SCREEN: nvidia-smi output listing the T4. Xbox CLI / Visual Studio / GDK version checks.]

"It's checking the GPU is really there, and setting up the Xbox tools."

[ON SCREEN: Devin's engine recommendation.]

"Engine. I didn't lock one in. I asked it to compare Unity, Unreal, Godot and straight DirectX, and tell me which one works best with the GDK on this machine. *[React to what it recommends.]*"

[ON SCREEN: Devin creating skills, BIBLE.md, contact sheets. Speed up in the edit.]

"It's writing the skills, the game bible, and slicing the reference videos."

[ON SCREEN: A contact sheet.]

"This is what it sees. Frame by frame. Snow, trees, the spray, how the skier lands."

[ON SCREEN: Devin stopping and posting the plan.]

"And it stops. It waits for me to say Approved. I like that. I get to read the plan before it builds anything."

"*[React to the actual plan: what it got right, what you changed.]* Approved."

### Phase 1: five prototypes

[ON SCREEN: The Step 2 prompt, then Devin working.]

"Now the fun part. Five ski-feel and controller prototypes, placeholder art. Plus the debug menu."

[ON SCREEN: The game running in the Computer viewer. You playing prototype 1 with the controller, then 2, and so on.]

"Here's the build, running on Devin's Windows machine. I'm playing it with my controller from inside the session."

"One... *[say what it feels like]*"

"Two... *[say what it feels like]*"

"*[Keep going through 3, 4, 5. React honestly, including if some are bad.]*"

[ON SCREEN: The comparison table Devin sent.]

"It gives me a table: what's different, what to try, what to feel for. I'm picking *[number]*, because *[reason]*."

### Tuning and corrections

[ON SCREEN: Debug menu open, moving sliders, clicking copy values.]

"Debug menu. I'm turning *[slider]* up because *[reason]*. Copy values."

[ON SCREEN: Pasting values and corrections into chat. Later, BIBLE.md rules section.]

"I paste the numbers back with my corrections. And look, it wrote them into the bible as rules. Next time I don't have to repeat myself."

### Phase 2: powder, touring, parallel Devins

[ON SCREEN: The Step 4 prompt. Then the child sessions appearing in the sidebar.]

"Phase 2. Powder, tracks, touring, the mountain, a first pass on the film look."

"There they are. Child sessions, one per system, each on its own branch. Snow, touring, terrain, look, bots."

[ON SCREEN: Click into one child session.]

"Each one only touches its own files, pushes its branch, and doesn't open a pull request. The main Devin merges them."

[ON SCREEN: Bot results or replay seeds, if shown.]

"And bots are skiing random lines trying to break it. Falling through the snow, getting stuck. Every failure gets saved and turned into a test."

[ON SCREEN: Computer viewer: powder turns, face-shot, skins, skin track, turbo, village in the valley.]

"*[React to what you see.]* Skins on. Skin track. Turbo. And there's the village down there."

[ON SCREEN: Screenshots next to your reference frames.]

"Side by side with my references. *[Say what matches and what doesn't.]*"

### Pull request and filming a segment

[ON SCREEN: The GitHub PR with the gameplay recording.]

"In the workshop labs, Devin plays the game itself and puts the recording in the pull request. So here's the proof. Not 'it works'. A video. And it should say whether it tested with a real controller or a fallback."

"Filming a segment comes in a later phase. Camera setups, replay mode, cutting the takes, the film-burn transitions. The Xbox plugin can even cut trailer clips. *[If you get there in this recording, show it and react. If not, say it's next.]*"

---

## 6. Outro / Teaser

[ON SCREEN: BIBLE.md, decisions.tsv and the PR side by side.]

"So that's the setup. Xbox plugin, T4 machine, skills, bible, references turned into frames, trick data, five prototypes, tuning, and powder and touring built in parallel."

"Next I'm playing it properly. Live playtest, controller in hand, saying what feels good and what doesn't. *[Add when/where if you want.]*"

"And I'm writing it all up as a blog post. Where the idea came from, Jared, the prompting method, and what Devin actually built, good and bad."

"If you've got ski clips with good double corks or grabs, send them. More frames for it to study."

[ON SCREEN: Final shot of the game or the birch frame. Cut.]

