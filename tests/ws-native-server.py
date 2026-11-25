import asyncio, pathlib, sys
import websockets
root=pathlib.Path(sys.argv[1])
async def handler(ws):
    with (root/"ws-connections").open("a") as f: f.write("open\n")
    try:
        async for msg in ws:
            if msg=="stall":
                (root/"ws-stall-started").touch()
                await ws.wait_closed()
                return
            await ws.send('{"value":"websocket '+msg+'"}')
    finally:
        with (root/"ws-connections").open("a") as f: f.write("closed\n")
async def main():
    async with websockets.serve(handler,"127.0.0.1",0) as server:
        (root/"ws-port").write_text(str(server.sockets[0].getsockname()[1]))
        await asyncio.Future()
asyncio.run(main())
