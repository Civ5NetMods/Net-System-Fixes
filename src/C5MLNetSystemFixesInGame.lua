local request=PopupPriority and PopupPriority["__Civ5ModLoader_12b7b28e_4384_4337_bdca_855387c8b75e_attach"]
if not request or request.kind~="InGame" then return end

local entry,screen=request.entry,{}
local path="/InGame/WorldView/MPList"
local signal=LuaEvents.SetKickPlayer
local listening=false
local function active()
    return listening and entry.scoreList==screen and entry.enabled and entry.state=="ready"
end

-- Both exits from ConfirmKick notify MPList of a hide, even when it stays
-- visible. Let the list restore its own OnUpdate after the dialog closes.
local function checkDialog()
    if not active() then return end
    local dialog=ContextPtr:LookUpControl(path.."/ConfirmKick")
    if not dialog then return end
    if not dialog:IsHidden() then return true end
    local list=ContextPtr:LookUpControl(path)
    if list and not list:IsHidden() then dialog:CallParentShowHideHandler(false) end
end
local function update()
    local ok,waiting=pcall(checkDialog)
    if not ok or not waiting then ContextPtr:ClearUpdate() end
    if not ok then print("Net System Fixes: unable to resume the player list: "..tostring(waiting)) end
end
local function opened()
    if active() then ContextPtr:SetUpdate(update) end
end
local function stop()
    if not listening then return end
    listening=false
    if entry.scoreList==screen then entry.scoreList=nil end
    ContextPtr:ClearUpdate()
    signal.Remove(opened)
end
local function start()
    if listening or not signal or not Game.IsNetworkMultiPlayer() then return end
    signal.Add(opened)
    listening=true
    entry.scoreList=screen
end
ContextPtr:SetShutdown(stop)
request.events={loaded=start,unload=stop}
