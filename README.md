# GD AI Coach v1.5.0 (Geode 6.1.0 / GD 2.2091 Windows)

Multi-language AI coach & encyclopedia integrated in Geometry Dash with 0% gameplay lag.

## What's New in v1.5.0
- **5 Languages Built-In (`ES`, `EN`, `PT`, `FR`, `DE`)**: switch languages with one click inside the popup header (`ES`/`EN`/`PT`/`FR`/`DE` button) or in Geode mod settings. Both the UI and the AI responses adapt automatically.
- **Fixed `TextArea` anchor alignment**: message cards now align cleanly from top-left (`{0, 1}`) so long responses never clip or overlap headers.
- **Send with `Enter` key**: press `Enter` to send messages immediately without clicking the Send button.
- **Enhanced text sanitization**: strips 4-byte emojis, markdown headings/asterisks, and Unicode punctuation so `chatFont.fnt` renders cleanly with zero broken glyphs.
- **Safer Editor integration & fast deterministic ID parser**: uses `LevelEditorLayer::get()` with menu fallbacks and zero-overhead ID extraction for instant "View <ID>" buttons.
