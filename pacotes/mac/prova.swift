// Confere o app aberto sem ninguém olhando: lê os textos da tela, clica neles e abre o vídeo gravado. Só para a máquina de teste do GitHub.
//   prova ve <foto.png>            fotografa a tela e escreve as janelas do app e os textos
//   prova cores <foto.png>         as cores da janela do app, em uma grade
//   prova clica <foto.png> <regex> clica no primeiro texto que combina
//   prova video <arquivo> [cores]        duração, tamanho e se dá para ler os quadros
import AppKit
import AVFoundation
import ScreenCaptureKit
import Vision
let a = CommandLine.arguments
func sai(_ t: String) -> Never { print("FALHOU: " + t); exit(1) }
struct Achado { let t: String; let p: CGPoint }
func le(_ foto: String) -> [Achado] {
	let p = Process(); p.executableURL = URL(fileURLWithPath: "/usr/sbin/screencapture"); p.arguments = ["-x", foto]
	try? p.run(); p.waitUntilExit()
	guard let im = NSImage(contentsOfFile: foto)?.cgImage(forProposedRect: nil, context: nil, hints: nil) else { sai("sem foto da tela") }
	let r = VNRecognizeTextRequest(); r.recognitionLevel = .accurate; r.recognitionLanguages = ["pt-BR", "en-US"]; r.usesLanguageCorrection = false
	do { try VNImageRequestHandler(cgImage: im).perform([r]) } catch { sai("leitura: \(error)") }
	let b = CGDisplayBounds(CGMainDisplayID())
	return (r.results ?? []).compactMap { o in
		guard let c = o.topCandidates(1).first else { return nil }
		return Achado(t: c.string, p: CGPoint(x: o.boundingBox.midX * b.width, y: (1 - o.boundingBox.midY) * b.height))
	}
}
final class Conta: NSObject, SCStreamOutput {
	var n = 0, cheios = 0; var cores = Set<UInt32>()
	func stream(_ s: SCStream, didOutputSampleBuffer b: CMSampleBuffer, of t: SCStreamOutputType) { 
		n += 1
		guard let im = CMSampleBufferGetImageBuffer(b) else { return }
		cheios += 1
		CVPixelBufferLockBaseAddress(im, .readOnly)
		let p = CVPixelBufferGetBaseAddress(im)!, l = CVPixelBufferGetBytesPerRow(im)
		for y in stride(from: 4, to: CVPixelBufferGetHeight(im), by: 16) { for x in stride(from: 4, to: CVPixelBufferGetWidth(im), by: 16) { cores.insert(p.load(fromByteOffset: y * l + x * (l / CVPixelBufferGetWidth(im) >= 8 ? 8 : 4), as: UInt32.self)) } }
		CVPixelBufferUnlockBaseAddress(im, .readOnly)
	}
}
switch a.count > 2 ? a[1] : "" {
case "ve":
	for w in CGWindowListCopyWindowInfo([.optionOnScreenOnly], kCGNullWindowID) as? [[String: Any]] ?? [] {
		let dono = w[kCGWindowOwnerName as String] as? String ?? "", l = w[kCGWindowBounds as String] as? [String: Double] ?? [:]
		if !["Dock", "Window Server", "Control Center", "SystemUIServer", "Wallpaper"].contains(dono) { print("janela de \(dono): \(Int(l["Width"] ?? 0))x\(Int(l["Height"] ?? 0)) em \(Int(l["X"] ?? 0)),\(Int(l["Y"] ?? 0))") }
	}
	print("textos: " + le(a[2]).map { $0.t }.joined(separator: " | "))
case "cores":
	print("licença para ver a tela: \(CGPreflightScreenCaptureAccess())")
	guard let im = NSImage(contentsOfFile: a[2]), let t = im.tiffRepresentation, let b = NSBitmapImageRep(data: t) else { sai("sem foto") }
	let k = Double(b.pixelsWide) / CGDisplayBounds(CGMainDisplayID()).width
	let ws = (CGWindowListCopyWindowInfo([.optionOnScreenOnly], kCGNullWindowID) as? [[String: Any]] ?? []).filter { ($0[kCGWindowOwnerName as String] as? String) == "Belero Stream" }
	guard let l = ws.compactMap({ $0[kCGWindowBounds as String] as? [String: Double] }).max(by: { $0["Width"]! < $1["Width"]! }) else { sai("sem janela") }
	for y in 0..<24 {
		print((0..<32).map { x in
			let c = b.colorAt(x: Int((l["X"]! + (Double(x) + 0.5) / 32 * l["Width"]!) * k), y: Int((l["Y"]! + (Double(y) + 0.5) / 24 * l["Height"]!) * k))
			return c.map { String(format: "%x%x%x", Int($0.redComponent * 15), Int($0.greenComponent * 15), Int($0.blueComponent * 15)) } ?? "xxx"
		}.joined(separator: " "))
	}
case "fluxo": // o mesmo caminho do motor, sem o motor: a máquina entrega a tela?
	let fim = DispatchSemaphore(value: 0), c = Conta()
	Task {
		do {
			let k = try await SCShareableContent.excludingDesktopWindows(false, onScreenWindowsOnly: true)
			guard let d = k.displays.first else { sai("sem monitor") }
			let g = SCStreamConfiguration(); g.width = 1024; g.height = 768; g.pixelFormat = a[2] == "meio" ? kCVPixelFormatType_64RGBAHalf : kCVPixelFormatType_32BGRA
			let s = SCStream(filter: SCContentFilter(display: d, excludingWindows: []), configuration: g, delegate: nil)
			try s.addStreamOutput(c, type: .screen, sampleHandlerQueue: DispatchQueue(label: "f"))
			try await s.startCapture(); try await Task.sleep(nanoseconds: 4_000_000_000); try await s.stopCapture()
			print("a máquina entregou \(c.n) avisos e \(c.cheios) imagens em 4 s, com \(c.cores.count) cores (\(a[2]))")
		} catch { print("FALHOU: \(error)") }
		fim.signal()
	}
	fim.wait()
case "clica":
	let v = le(a[2])
	guard let q = v.first(where: { $0.t.range(of: a[3], options: [.regularExpression, .caseInsensitive]) != nil }) else { sai("não achei \(a[3]) na tela") }
	for t in [CGEventType.mouseMoved, .leftMouseDown, .leftMouseUp] {
		CGEvent(mouseEventSource: nil, mouseType: t, mouseCursorPosition: q.p, mouseButton: .left)?.post(tap: .cghidEventTap)
		usleep(120000)
	}
	print("cliquei em \"\(q.t)\" (\(Int(q.p.x)),\(Int(q.p.y)))")
case "video":
	let v = AVURLAsset(url: URL(fileURLWithPath: a[2])), fim = DispatchSemaphore(value: 0)
	Task {
		do {
			let d = try await v.load(.duration).seconds, vs = try await v.loadTracks(withMediaType: .video), sons = try await v.loadTracks(withMediaType: .audio)
			guard let t = vs.first else { sai("sem imagem no vídeo") }
			let s = try await t.load(.naturalSize), r = try AVAssetReader(asset: v), o = AVAssetReaderTrackOutput(track: t, outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA])
			r.add(o); r.startReading(); var n = 0; var cores = Set<UInt32>(), grade = ""
			while let q = o.copyNextSampleBuffer() {
				n += 1
				if n % 20 != 0 { continue }
				guard let im = CMSampleBufferGetImageBuffer(q) else { continue }
				CVPixelBufferLockBaseAddress(im, .readOnly)
				let b = CVPixelBufferGetBaseAddress(im)!, l = CVPixelBufferGetBytesPerRow(im)
				for y in stride(from: 8, to: CVPixelBufferGetHeight(im), by: 24) { for x in stride(from: 8, to: CVPixelBufferGetWidth(im), by: 24) { cores.insert(b.load(fromByteOffset: y * l + x * 4, as: UInt32.self) & 0xF8F8F8) } }
				let W = CVPixelBufferGetWidth(im), H = CVPixelBufferGetHeight(im)
				grade = ""
				for y in 0..<9 {
					for x in 0..<16 {
						let py = (y * 2 + 1) * H / 18, px = (x * 2 + 1) * W / 32
						let cor: UInt32 = b.load(fromByteOffset: py * l + px * 4, as: UInt32.self)
						grade += String(format: "%06x ", cor & 0xFFFFFF)
					}
					grade += "\n"
				}
				CVPixelBufferUnlockBaseAddress(im, .readOnly)
			}
			print("vídeo: \(Int(s.width))x\(Int(s.height)), \(String(format: "%.1f", d)) s, \(n) quadros lidos, \(sons.count) som, \(cores.count) cores" + (r.status == .completed && n > 0 ? "" : " FALHOU: não deu para ler até o fim") + (cores.count < (a.count > 3 ? Int(a[3])! : 20) ? " FALHOU: imagem vazia" : ""))
			print(grade)
			if r.status != .completed || n == 0 || cores.count < (a.count > 3 ? Int(a[3])! : 20) { exit(1) }
		} catch { print("FALHOU: \(error)") }
		fim.signal()
	}
	fim.wait()
default: sai("uso: prova ve|cores|clica|video ...")
}
