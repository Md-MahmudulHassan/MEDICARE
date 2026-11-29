import AppProvider from '@/components/AppProvider'
import Navbar from '@/components/Navbar'
export default function AppLayout({ children }) {
  return (<AppProvider><Navbar /><main className="wrap">{children}</main></AppProvider>)
}
