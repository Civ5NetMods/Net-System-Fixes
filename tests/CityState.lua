-- Exercise the signed add-on with the two synchronous notifications sent
-- around a redraw. No game input, player commands or kick dialog required.
local link={kind="InGame",entry={enabled=true,state="ready"}}
local player,alive,atWar=0,true,false
local balance,rate,shown,payments=1200,10,0,0
local price,available,influence,open=500,false,0,false
local env={
    PopupPriority={__Civ5ModLoader_12b7b28e_4384_4337_bdca_855387c8b75e_attach=link},
    ContextPtr={SetShutdown=function(self,f)self.stop=f end,ClearUpdate=function()end},
    Game={IsNetworkMultiPlayer=function()return true end,GetActivePlayer=function()return player end},
    Players={[22]={IsAlive=function()return alive end}},LuaEvents={}
}
local controls={
    GiveStack={IsHidden=function()return not open end},
    GiveButton={IsHidden=function()return atWar end}
}
local file=assert(io.open([==[@UI@.lua]==],"rb"))
local source=file:read("*a")
file:close()
local function attach()
    setfenv(assert(loadstring(source)),setmetatable(env,{__index=_G}))()
    link.events.loaded()
    return link.events
end
local callbacks=attach()
local function show()
    open=true
    shown=shown+1
    available=balance>=price
    influence=rate
end
-- Use the game's Back and payment handlers. Only the treasury and the
-- command sink are simulated. A redraw itself must never send a gift.
local popup=assert(io.open([==[@GAME@\Assets\DLC\Expansion2\UI\InGame\Popups\CityStateDiploPopup.lua]==],"rb"))
local lua=popup:read("*a")
popup:close()
local function method(name)
    return assert(lua:match("function%s+"..name.."%s*%b()%s*.-\nend")).."\n"
end
env.Players[0]={GetGold=function()return balance end}
env.Game.DoMinorGoldGift=function(id,amount)
    assert(id==22 and amount==price and balance>=amount)
    balance=balance-amount
    payments=payments+1
end
controls.GiveStack.SetHide=function(_,hidden)open=not hidden end
controls.TakeStack={SetHide=function()end}
controls.ButtonStack={SetHide=function()end}
env.Controls=controls
env.UpdateButtonStack=function()end
env.g_iMinorCivID=22
env.iGoldGiftMedium=price
setfenv(assert(loadstring(method("OnMediumGold")..method("OnCloseGive"))),env)()
local function redraw(change)
    local state={}
    callbacks.cityStateRefreshing(22,controls,state)
    open=false
    local id=change and change() or 22
    callbacks.cityStateRefreshed(id,controls,state,show)
end
redraw()
assert(not open and shown==0)
show()
for i=1,5 do
    balance=i*150
    rate=rate+1
    redraw()
    assert(open and available==(balance>=price) and influence==rate and shown==i+1)
    if not available then env.OnMediumGold() end
    assert(open and payments==0)
end
env.OnCloseGive()
redraw()
assert(not open)
show()
assert(available)
env.OnMediumGold()
redraw()
assert(not open and payments==1 and balance==250)
show()
redraw(function()atWar=true end)
assert(not open)
atWar=false
show()
redraw(function()alive=false end)
assert(not open)
alive=true
show()
redraw(function()return 23 end)
assert(not open)
show()
redraw(function()player=1 end)
assert(not open)
show()
redraw(function()link.entry.enabled=false end)
assert(not open)
link.entry.enabled=true
show()
local old=callbacks
redraw(function()attach() end)
assert(not open)
old.unload()
callbacks=link.events
show()
redraw()
assert(open)
redraw(env.ContextPtr.stop)
assert(not open)
return "PASS city-state gifts, repeated refresh, treasury, influence, back, war, disabled and stale contexts"
