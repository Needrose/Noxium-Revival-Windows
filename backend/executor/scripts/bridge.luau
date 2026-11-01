-- bridge made by @yeenrux

pcall(function()
    local CoreGui = game:GetService("CoreGui")
    local RunService = game:GetService("RunService")
    local RobloxGui = CoreGui:FindFirstChild("RobloxGui")

    -- jtlyk the "YEEN" intvalue is what we watch to know when to run modules

    local old = RobloxGui:FindFirstChild("YEEN")
    if old then
        old:Destroy()
    end

    local bridge = Instance.new("IntValue")
    bridge.Name = "YEEN"
    bridge.Parent = RobloxGui

    _G.__YEEN = bridge

    local lv = bridge.Value

    RunService.Heartbeat:Connect(function()
        local cv = bridge.Value

        if cv == lv then
            return
        end

        lv = cv

        -- look this up at fire time, not bootstrap: during bootstrap
        -- PlayerListManager+0x8 is still spoofed to this donor
        pcall(function()
            require(RobloxGui.Modules.PlayerList.PlayerListManager)
        end)
    end)

    print("bridge loaded")
end)
