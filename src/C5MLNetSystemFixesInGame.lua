local request=PopupPriority and PopupPriority["__Civ5ModLoader_12b7b28e_4384_4337_bdca_855387c8b75e_attach"]
if not request or request.kind~="InGame" then return end

local entry,screen=request.entry,{}
local path="/InGame/WorldView/MPList"
local signal=LuaEvents.SetKickPlayer
local loaded=false
local function active()
    return loaded and entry.nsfWorld==screen and entry.enabled and entry.state=="ready"
end

-- Stock OnDisplay always goes back to the main menu. Preserve a choice only
-- across this redraw, never across Back, a purchase or another popup.
local function beforeCityState(id,controls,state)
    if active() and not controls.GiveStack:IsHidden() then
        state[screen]={target=id,player=Game.GetActivePlayer()}
    end
end
local function afterCityState(id,controls,state,showGifts)
    local saved=state[screen]
    if not saved or not active() or saved.target~=id or saved.player~=Game.GetActivePlayer() then return end
    state[screen]=nil
    local minor=Players[id]
    if minor and minor:IsAlive() and not controls.GiveButton:IsHidden() and controls.GiveStack:IsHidden() then
        -- Recompute all choices from the current treasury and influence.
        showGifts()
    end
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
    if not loaded then return end
    loaded=false
    if entry.nsfWorld==screen then entry.nsfWorld=nil end
    ContextPtr:ClearUpdate()
    if signal then signal.Remove(opened) end
end
local function start()
    if loaded or not Game.IsNetworkMultiPlayer() then return end
    loaded=true
    entry.nsfWorld=screen
    if signal then signal.Add(opened) end
end
ContextPtr:SetShutdown(stop)
request.events={loaded=start,unload=stop,
    cityStateRefreshing=beforeCityState,cityStateRefreshed=afterCityState}
